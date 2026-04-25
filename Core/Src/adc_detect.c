/*ADC采样计算逻辑：
ADC时钟：12MHz,采样时间：71.5，单个采样总周期：采样时间+12.5=84个周期，4个通道
一轮扫描4个通道：4*84=336个周期
采样频率=ADC时钟/总周期=35714Hz
*/

#include "adc_detect.h"
/* ================== 参数 ================== */
/* 浮点基线用于 IIR 跟随：
    - 使用浮点可以避免小幅抖动在整数运算中的舍入误差
    - `baseline_f` 保存当前的浮点基线估计，`baseline_f_inited` 标志是否已被第一次初始化
*/
static float baseline_f[CHANNEL_NUM];   // 浮点基线缓冲（与 adc_base.baseline 对应）
static uint8_t baseline_f_inited = 0;   // 0: 未初始化，1: 已初始化

ADC_Detect_Config_t adc_detect_cfg = {
    .gain = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f },

    /* 根据实际差分电压来调 */
    .small_v_min = SMALL_V_MIN,
    .small_v_max = SMALL_V_MAX,
    .large_v_min = LARGE_V_MIN,
    .large_ch_min = 1U,

    .md_small_v_min = MD_SMALL_V_MIN,

    .small_debounce_ms = 1U,
    .large_debounce_ms = 1U,

    .small_interval_ms = 25U,
    .large_interval_ms = 500U,

    .baseline_sample_cnt = 100U
};

ADC_Base_t adc_base = {0};

ADC_Detect_State_t adc_detect_state = {
    .valid_ball = BALL_NONE,
    .last_trigger = 0U
};

//ADC原始值转化为电压值
static float adc_to_voltage(uint16_t adc)
{
    return (float)adc * ADC_REF_VOLTAGE / ADC_RESOLUTION;
}

//采集ADC基线
static void capture_baseline(uint16_t cnt)
{
    /*
     * 采样计数为 `cnt`，通过多次读取 ADC DMA 缓冲并累加求平均。
     */
    uint32_t sum[CHANNEL_NUM] = {0};

    /* 等待短暂时间让 ADC/DMA 稳定（例如刚启动 ADC 后需时间） */
    HAL_Delay(20);

    /* 连续读取 cnt 次，每次把各通道当前的 ADC 值累加到 sum */
    for (uint16_t i = 0; i < cnt; i++) {
        for (uint8_t ch = 0; ch < CHANNEL_NUM; ch++) {
            /* adc_dma_buf[ch]：来自 DMA 的最新 ADC 原始码 */
            sum[ch] += adc_dma_buf[ch];
        }
        /* 每次读之间短延时，避免总是读到同一次转换的数据 */
        HAL_Delay(1);
    }

    /* 用累计和除以样本数，得到整数基线值，写入 adc_base.baseline */
    for (uint8_t ch = 0; ch < CHANNEL_NUM; ch++) {
        adc_base.baseline[ch] = (uint16_t)(sum[ch] / cnt);
    }

    /* 标记基线已准备好，后续检测可以使用该基线 */
    adc_base.baseline_ready = 1;
}

//计算各个通道值计算差值
void adc_detect_get_vdiff(float out_vdiff[CHANNEL_NUM])
{
    if (!out_vdiff) return;

    for (uint8_t ch = 0; ch < CHANNEL_NUM; ch++) {
        uint16_t base = adc_base.baseline[ch];
        uint16_t cur  = adc_dma_buf[ch];
        uint16_t diff = (cur > base) ? (cur - base) : (base - cur);

        float v = adc_to_voltage(diff);
        out_vdiff[ch] = v * adc_detect_cfg.gain[ch];
    }
}

/* ================== 判定逻辑 ================== */
static bool is_small_by_v(float vdiff[CHANNEL_NUM])
{
    /* 仅前四路参与常规判定，MD(索引0)单独处理 */
    for (uint8_t ch = 1U; ch < CHANNEL_NUM; ch++) {
        if (vdiff[ch] >= adc_detect_cfg.small_v_min &&
            vdiff[ch] <= adc_detect_cfg.small_v_max) {
            return true;
        }
    }
    return false;
}

static bool is_large_by_v(float vdiff[CHANNEL_NUM])
{
    uint8_t cnt = 0;
    /* 仅前四路参与常规判定，MD(索引0)单独处理 */
    for (uint8_t ch = 1U; ch < CHANNEL_NUM; ch++) {
        if (vdiff[ch] >= adc_detect_cfg.large_v_min) {
            cnt++;
        }
    }
    return (cnt >= adc_detect_cfg.large_ch_min);
}

static bool is_md_small_by_v(float vdiff[CHANNEL_NUM])
{
    float md_v = vdiff[0];
    return (md_v >= adc_detect_cfg.md_small_v_min);
}

/* ================== 初始化 ================== */
void adc_detect_init(void)
{
    memset(&adc_detect_state, 0, sizeof(adc_detect_state));
    memset(&adc_base, 0, sizeof(adc_base));

    /* 只做 baseline 自动采样，不做任何“按压校准” */
    if (adc_detect_cfg.baseline_sample_cnt < 10) {
        adc_detect_cfg.baseline_sample_cnt = 10;
    }
    capture_baseline(adc_detect_cfg.baseline_sample_cnt);
}

//无击打时更新基线
static void baseline_follow_when_quiet(void)
{
    if (!adc_base.baseline_ready) return;
    /*
     * 防止把刚发生的敲击残波学进基线：只有在距离上次触发有足够恢复时间时才跟随。
     * 这里使用 80ms 的恢复窗（经验值），可根据需要调整。
     */
    uint32_t now = HAL_GetTick();
    if (now - adc_detect_state.last_trigger < 80) return;

    /* 计算当前各通道的差分电压（绝对值） */
    float vdiff[CHANNEL_NUM];
    adc_detect_get_vdiff(vdiff);

    /* 判定是否处于“安静”状态：所有通道的 vdiff 都非常小（例如 < 0.02V）
       这里阈值选择比最小触发阈值要小很多，以避免误将微小触发学进基线 */
    bool quiet = true;
    for (uint8_t ch = 0; ch < CHANNEL_NUM; ch++) {
        if (vdiff[ch] > 0.02f) { quiet = false; break; }
    }
    if (!quiet) return; // 非安静时不更新基线

    /* 如果浮点基线尚未初始化，使用当前整数基线做初始值 */
    if (!baseline_f_inited) {
        for (uint8_t ch = 0; ch < CHANNEL_NUM; ch++)
            baseline_f[ch] = (float)adc_base.baseline[ch];
        baseline_f_inited = 1;
    }

    /* 使用一阶 IIR（指数移动平均）更新浮点基线：
       baseline_f += alpha * (cur - baseline_f)
       alpha 越小跟随越慢（更鲁棒但响应慢），alpha=0.002 是经验值 */
    const float alpha = 0.005f; // 可调范围 0.001 ~ 0.01
    for (uint8_t ch = 0; ch < CHANNEL_NUM; ch++) {
        float cur = (float)adc_dma_buf[ch];
        baseline_f[ch] += alpha * (cur - baseline_f[ch]);

        /* 把浮点基线转换回整数存入主基线数组，+0.5f 用于四舍五入 */
        adc_base.baseline[ch] = (uint16_t)(baseline_f[ch] + 0.5f);
    }
}

/* ================== 主处理（循环调用） ================== */
void adc_detect_process(WS2812_Device_t *dev)
{
    if (dev == NULL) return;

    if (!adc_base.baseline_ready) return;

    ws2812_hit_blink_service(dev);

    uint32_t now = HAL_GetTick();
    float vdiff[CHANNEL_NUM];

    adc_detect_get_vdiff(vdiff);

    bool large = is_large_by_v(vdiff);
    bool small = (!large) && is_small_by_v(vdiff);
    bool md_by_adc = is_md_small_by_v(vdiff);
    bool middle_hit = (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_13) == GPIO_PIN_SET);
    bool md_mode = md_by_adc || middle_hit;

    /* 时间型消抖：检测到持续满足阈值一段时间才认为有效 */
    static uint32_t debounce_ts = 0;
    static bool debouncing = false;
    static bool last_was_large = false;
    static bool last_was_small = false;

    if (large || small) {
        if (!debouncing) {
            debouncing = true;
            debounce_ts = now;
            last_was_large = large;
            last_was_small = small;
        } else {
            /* 如果过程中类型变化，重新计时（避免边界抖动） */
            if ((large != last_was_large) || (small != last_was_small)) {
                debounce_ts = now;
                last_was_large = large;
                last_was_small = small;
            }

            /* 触发判断 */
            if (large &&
                (now - debounce_ts >= adc_detect_cfg.large_debounce_ms) &&
                (now - adc_detect_state.last_trigger >= adc_detect_cfg.large_interval_ms)) {

                adc_detect_state.valid_ball = md_mode ? BALL_MD_LARGE : BALL_LARGE;
                adc_detect_state.last_trigger = now;
                debouncing = false;
                ws2812_hit_blink_blue_twice(dev);
            }

            if (small &&
                (now - debounce_ts >= adc_detect_cfg.small_debounce_ms) &&
                (now - adc_detect_state.last_trigger >= adc_detect_cfg.small_interval_ms)) {

                adc_detect_state.valid_ball = md_mode ? BALL_MD_SMALL : BALL_SMALL;
                adc_detect_state.last_trigger = now;
                debouncing = false;
                ws2812_hit_blink_blue_twice(dev);
            }
        }
    } else {
        debouncing = false;
    }

    if (!(large || small)) {
        baseline_follow_when_quiet();
    }
}


/* ================== 读取接口 ================== */
BALL adc_detect_get_valid_ball(void)
{
    BALL b = adc_detect_state.valid_ball;
    adc_detect_state.valid_ball = BALL_NONE;
    return b;
}
