#include "ws2812.h"

volatile uint8_t ws2812_pause_flag = 0;
volatile uint8_t g_armor_r = 0;
volatile uint8_t g_armor_g = 0;
volatile uint8_t g_armor_b = 255;

#define HIT_BLINK_COUNT   2U
#define HIT_ON_MS         40U
#define HIT_OFF_MS        40U

#define COLOR_OFF   0x05U
#define COLOR_RED   0x06U
#define COLOR_GREEN 0x07U
#define COLOR_BLUE  0x08U

typedef struct {
    uint8_t active;
    uint8_t phase;
    uint8_t cycle;
    uint8_t saved_r;
    uint8_t saved_g;
    uint8_t saved_b;
    uint8_t saved_pause;
    uint32_t next_tick;
} HitBlinkState_t;

static HitBlinkState_t hit_blink_state = {0};

static void ws2812_delay_us(uint32_t us)
{
    // 粗略延时即可（只用于reset间隔，不用于波形）
    uint32_t ticks = (SystemCoreClock / 1000000U) * us;
    while (ticks--) { __NOP(); }
}

static void ws2812_reset_blocking(WS2812_Device_t *dev)
{
    // 发送全0，让DIN保持低电平足够长
    memset(dev->tx_buf, 0x00, WS2812_RESET_BYTES);
    (void)HAL_SPI_Transmit(dev->hspi, dev->tx_buf, WS2812_RESET_BYTES, 50);
    ws2812_delay_us(300);
}

void ws2812_init(WS2812_Device_t *dev, SPI_HandleTypeDef *hspi, uint16_t led_num)
{
    if (!dev || !hspi) return;
    if (led_num == 0 || led_num > WS2812_MAX_LED) return;

    memset(dev, 0, sizeof(*dev));
    dev->hspi = hspi;
    dev->led_num = led_num;

    // 上电后先给WS2812一点稳定时间（电源缓升/上电乱锁存很常见）
    HAL_Delay(10);

    // 先做一次强复位（低电平>50us）
    ws2812_reset_blocking(dev);

    // 连续发几次全灭帧，把上电乱数据“冲掉”
    ws2812_fill(dev, 0, 0, 254);
    for (int i = 0; i < 4; i++) {
        ws2812_encode(dev);
        (void)ws2812_send(dev, 50);
        ws2812_delay_us(300);
    }
}

void ws2812_set_color(WS2812_Device_t *dev, uint16_t index, uint8_t r, uint8_t g, uint8_t b)
{
    if (!dev) return;
    if (index >= dev->led_num) return;
    dev->led_buf[index].r = r;
    dev->led_buf[index].g = g;
    dev->led_buf[index].b = b;
}

void ws2812_fill(WS2812_Device_t *dev, uint8_t r, uint8_t g, uint8_t b)
{
    if (!dev) return;
    for (uint16_t i = 0; i < dev->led_num; i++) {
        dev->led_buf[i].r = r;
        dev->led_buf[i].g = g;
        dev->led_buf[i].b = b;
    }
}

void ws2812_encode(WS2812_Device_t *dev)
{
    if (!dev) return;

    uint16_t len = (uint16_t)(dev->led_num * WS2812_SPI_BYTES_PER_LED + WS2812_RESET_BYTES);
    memset(dev->tx_buf, 0x00, len);

    uint32_t idx = 0;

    for (uint16_t i = 0; i < dev->led_num; i++) {
        // WS2812是GRB顺序
        uint8_t grb[3] = { dev->led_buf[i].g, dev->led_buf[i].r, dev->led_buf[i].b };

        for (uint8_t c = 0; c < 3; c++) {
            for (int8_t bit = 7; bit >= 0; bit--) {
                dev->tx_buf[idx++] = (grb[c] & (1U << bit)) ? WS2812_CODE1 : WS2812_CODE0;
            }
        }
    }

    // reset尾巴已经在memset里清0了，这里不用再写也行
    // for (uint16_t k = 0; k < WS2812_RESET_BYTES; k++) dev->tx_buf[idx++] = 0x00;
}

HAL_StatusTypeDef ws2812_send(WS2812_Device_t *dev, uint32_t timeout_ms)
{
    if (ws2812_pause_flag) return HAL_BUSY;
    if (!dev || !dev->hspi) return HAL_ERROR;

    uint32_t t0 = HAL_GetTick();
    while (HAL_SPI_GetState(dev->hspi) != HAL_SPI_STATE_READY) {
        if ((HAL_GetTick() - t0) > timeout_ms) return HAL_TIMEOUT;
    }

    dev->dma_done = 0;

    uint16_t len = (uint16_t)(dev->led_num * WS2812_SPI_BYTES_PER_LED + WS2812_RESET_BYTES);
    HAL_StatusTypeDef st = HAL_SPI_Transmit_DMA(dev->hspi, dev->tx_buf, len);
    if (st != HAL_OK) return st;

    t0 = HAL_GetTick();
    while (!dev->dma_done) {
        if ((HAL_GetTick() - t0) > timeout_ms) return HAL_TIMEOUT;
    }

    // 关键：DMA完成≠SPI移位完成，必须等BSY清零
    t0 = HAL_GetTick();
    while (__HAL_SPI_GET_FLAG(dev->hspi, SPI_FLAG_BSY)) {
        if ((HAL_GetTick() - t0) > timeout_ms) return HAL_TIMEOUT;
    }

    ws2812_delay_us(200); // 给reset留点余量
    return HAL_OK;
}

void ws2812_spi_tx_cplt_isr(WS2812_Device_t *dev)
{
    if (dev) dev->dma_done = 1;
}

void ws2812_set_all(WS2812_Device_t *dev, uint8_t r, uint8_t g, uint8_t b)
{
    ws2812_fill(dev, r, g, b);
}

void ws2812_show(WS2812_Device_t *dev)
{
    if (dev == NULL) return;
    ws2812_encode(dev);
    ws2812_send(dev, 50);
}

void ws2812_hit_blink_service(WS2812_Device_t *dev)
{
    if (dev == NULL || !hit_blink_state.active) return;

    uint32_t now = HAL_GetTick();
    if (hit_blink_state.next_tick != 0U && (int32_t)(now - hit_blink_state.next_tick) < 0) {
        return;
    }

    if (hit_blink_state.phase == 0U) {
        ws2812_set_all(dev, 0, 0, 0);
        ws2812_show(dev);
        hit_blink_state.phase = 1U;
        hit_blink_state.next_tick = now + HIT_OFF_MS;
        return;
    }

    ws2812_set_all(dev, hit_blink_state.saved_r, hit_blink_state.saved_g, hit_blink_state.saved_b);
    ws2812_show(dev);
    hit_blink_state.cycle++;

    if (hit_blink_state.cycle >= HIT_BLINK_COUNT) {
        ws2812_set_all(dev, hit_blink_state.saved_r, hit_blink_state.saved_g, hit_blink_state.saved_b);
        ws2812_show(dev);
        ws2812_pause_flag = hit_blink_state.saved_pause;
        hit_blink_state.active = 0U;
        hit_blink_state.phase = 0U;
        hit_blink_state.cycle = 0U;
        hit_blink_state.next_tick = 0U;
        return;
    }

    hit_blink_state.phase = 0U;
    hit_blink_state.next_tick = now + HIT_ON_MS;
}

void ws2812_hit_blink_blue_twice(WS2812_Device_t *dev)
{
    if (dev == NULL) return;
    if (hit_blink_state.active) return;

    hit_blink_state.saved_r = g_armor_r;
    hit_blink_state.saved_g = g_armor_g;
    hit_blink_state.saved_b = g_armor_b;

    hit_blink_state.saved_pause = ws2812_pause_flag;
    ws2812_pause_flag = 0;

    hit_blink_state.active = 1U;
    hit_blink_state.phase = 0U;
    hit_blink_state.cycle = 0U;
    hit_blink_state.next_tick = 0U;

    ws2812_hit_blink_service(dev);
}

void armor_set_color(uint8_t color)
{
    uint8_t r = 0, g = 0, b = 0;
    switch (color) {
        case COLOR_OFF:
            r = 0;   g = 0;   b = 0;
            break;
        case COLOR_RED:
            r = 255; g = 0;   b = 0;
            break;
        case COLOR_GREEN:
            r = 0;   g = 255; b = 0;
            break;
        case COLOR_BLUE:
            r = 0;   g = 0;   b = 255;
            break;
        default:
            r = 0;   g = 255; b = 255;
            break;
    }

    g_armor_r = r;
    g_armor_g = g;
    g_armor_b = b;

    ws2812_set_all(&ws2812_dev, r, g, b);
    ws2812_show(&ws2812_dev);
}
