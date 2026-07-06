#include "tsuki_app.h"

int main(void)
{
    /*
     * In CubeIDE, call HAL_Init(), SystemClock_Config(), MX_GPIO_Init(),
     * MX_I2C*_Init(), MX_USART*_UART_Init(), MX_SPI*_Init() before TsukiApp_Init().
     */
    TsukiApp_Init();
    while (1) {
        TsukiApp_Task();
    }
}

