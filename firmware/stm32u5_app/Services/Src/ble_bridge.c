#include "ble_bridge.h"
#include "hal_port.h"
#include <string.h>

static uint16_t s_seq;
static bool s_connected;
static uint8_t s_rx[TSUKI_FRAME_MAX_LEN * 2u];
static size_t s_rx_len;

void BleBridge_Init(void)
{
    s_seq = 1;
    s_connected = false;
    s_rx_len = 0;
    TsukiHal_GpioWrite(TSUKI_PIN_BLE_EN, true);
    TsukiHal_GpioWrite(TSUKI_PIN_BLE_RST, false);
    TsukiHal_Delay(10u);
    TsukiHal_GpioWrite(TSUKI_PIN_BLE_RST, true);
}

void BleBridge_Task(void)
{
    if (s_rx_len < sizeof(s_rx)) {
        s_rx_len += TsukiHal_UartRead(TSUKI_UART_BLE, &s_rx[s_rx_len], sizeof(s_rx) - s_rx_len);
    }
}

bool BleBridge_IsConnected(void)
{
    return s_connected;
}

TsukiStatus BleBridge_Send(TsukiPacketType type, const uint8_t *payload, uint16_t len)
{
    uint8_t frame[TSUKI_FRAME_MAX_LEN];
    size_t n = TsukiProtocol_Encode(type, s_seq++, payload, len, frame, sizeof(frame));
    if (n == 0u) return TSUKI_E_BAD_ARG;
    return TsukiHal_UartWrite(TSUKI_UART_BLE, frame, n);
}

bool BleBridge_ReadFrame(TsukiFrame *frame)
{
    if (!frame) return false;
    for (size_t i = 0; i + TSUKI_FRAME_HEADER_LEN + TSUKI_FRAME_CRC_LEN <= s_rx_len; ++i) {
        if (s_rx[i] != TSUKI_FRAME_MAGIC0 || s_rx[i + 1u] != TSUKI_FRAME_MAGIC1) continue;
        uint16_t len = (uint16_t)s_rx[i + 6u] | ((uint16_t)s_rx[i + 7u] << 8);
        size_t total = TSUKI_FRAME_HEADER_LEN + len + TSUKI_FRAME_CRC_LEN;
        if (i + total > s_rx_len) break;
        if (TsukiProtocol_Decode(&s_rx[i], total, frame) == TSUKI_OK) {
            memmove(s_rx, &s_rx[i + total], s_rx_len - i - total);
            s_rx_len -= i + total;
            if (frame->type == TSUKI_PKT_HELLO) s_connected = true;
            return true;
        }
    }
    if (s_rx_len > TSUKI_FRAME_MAX_LEN) {
        memmove(s_rx, &s_rx[s_rx_len - TSUKI_FRAME_MAX_LEN], TSUKI_FRAME_MAX_LEN);
        s_rx_len = TSUKI_FRAME_MAX_LEN;
    }
    return false;
}

