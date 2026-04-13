#include <stdio.h>

#include "HAL_UART.h"
#include "pico/stdlib.h"

int main(void)
{
    static const uint8_t banner[] = "SOILSENSOR UART HAL ready\r\n";
    HAL_UART_Handle *uart;
    HAL_UART_Config cfg;
    HAL_UART_Status status;

    stdio_init_all();

    uart = HAL_UART_Create(UART_PORT_1);
    HAL_UART_GetDefaultConfig(&cfg);
    cfg.baudrate = 115200u;
    cfg.tx_pin = 0;
    cfg.rx_pin = 1;

    status = HAL_UART_Init(uart, &cfg);
    if (status == HAL_UART_STATUS_OK)
    {
        (void)HAL_UART_Write(uart, banner, sizeof(banner) - 1u);
    }

    while (true)
    {
        uint8_t c;

        if (HAL_UART_Getc(uart, &c) == HAL_UART_STATUS_OK)
        {
            (void)HAL_UART_Putc(uart, c);
        }

        sleep_ms(10);
    }
}
