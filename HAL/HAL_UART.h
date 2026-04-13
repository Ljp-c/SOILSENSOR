#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
typedef enum 
{
    UART_PORT_1,
    UART_PORT_2,
    UART_PORT_3,
    UART_PORT_4,
    UART_PORT_5,
    UART_PORT_6,
    UART_PORT_7,
    UART_PORT_8
}UartPort;


typedef struct {
    void (*init)(struct );
    void (*deinit)(struct );
    void (*setBaudrate)(uint32_t baudrate);
    void (*setFormat)(uint8_t dataBits, uint8_t stopBits, uint8_t parity);
    void (*setFlowControl)(bool cts, bool rts);
    void (*setIrqsEnabled)(bool rxHasData, bool txNeedsData);
//setup
    void (*write)(const uint8_t *data, size_t length);
    void (*read)(uint8_t *buffer, size_t length);
    bool (*isWritable)(void);
    bool (*isReadable)(void);
//generic input/output
    void (*uartPutc)(char c);
    void (*uartGetc)();
    void (*uartPuts)(const char *s);
    void (*uartPutcRaw)(char *c);
//uart-specific operations and aliases

void (*uartSetBreak)(bool en);
void (*uartDefaultTxWaitBlock)();


// en: assert break condition (TX held low) if true. Clear break condition if false.
} UartVTable;

typedef struct
{



};