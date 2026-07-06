#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TSUKI_BLE_SERVICE_UUID "7a000001-544b-4957-4154-43482d553500"
#define TSUKI_BLE_NOTIFY_UUID  "7a000002-544b-4957-4154-43482d553500"
#define TSUKI_BLE_WRITE_UUID   "7a000003-544b-4957-4154-43482d553500"
#define TSUKI_BLE_MAX_CHUNK    180u

typedef void (*TsukiBleNotifyFn)(const uint8_t *data, size_t len);
typedef void (*TsukiBleUartWriteFn)(const uint8_t *data, size_t len);

static TsukiBleNotifyFn s_notify;
static TsukiBleUartWriteFn s_uart_write;
static bool s_connected;

void TsukiBleBridge_Init(TsukiBleNotifyFn notify_fn, TsukiBleUartWriteFn uart_write_fn)
{
    s_notify = notify_fn;
    s_uart_write = uart_write_fn;
    s_connected = false;
}

void TsukiBleBridge_OnConnect(void)
{
    s_connected = true;
}

void TsukiBleBridge_OnDisconnect(void)
{
    s_connected = false;
}

void TsukiBleBridge_OnWriteCharacteristic(const uint8_t *data, size_t len)
{
    if (!data || !len || !s_uart_write) return;
    s_uart_write(data, len);
}

void TsukiBleBridge_OnU5FrameFromUart(const uint8_t *data, size_t len)
{
    if (!s_connected || !s_notify || !data) return;
    while (len) {
        size_t chunk = len > TSUKI_BLE_MAX_CHUNK ? TSUKI_BLE_MAX_CHUNK : len;
        s_notify(data, chunk);
        data += chunk;
        len -= chunk;
    }
}
