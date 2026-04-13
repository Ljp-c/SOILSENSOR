#include "HAL_UART.h"
#include <stdio.h>
#include <stdlib.h>


struct Uart_object_t{
const UartVTable *vtable;
uart_inst_t *const inst;
};

static struct Uart_object_t Uart0;
static struct Uart_object_t Uart1;

Uart_Handle * UartPico_create(uint id)
{
        struct Uart_object_t* obj=NULL;
    switch (id)
    {
    case 0:
        obj=&Uart0; obj->inst=uart0; 
    break;
    case 1:
        obj=&Uart1; obj->inst=uart1; 
    break;
    default:
        return NULL;
    break;
    }
        obj->vtable=&uartPico_vtable; 
    return (Uart_Handle *)obj;

}

static uint uartPico_init(Uart_Handle* self,uint baudrate)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    return= uart_init(obj->inst, baudrate);  
}

static void uartPico_deinit(Uart_Handle* self)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_deinit(obj->inst);
}

static uint uartPico_setBaudrate(Uart_Handle* self, uint baudrate)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    return uart_set_baudrate(obj->inst, baudrate);
}

static void uartPico_setFormat(Uart_Handle* self, uint8_t dataBits, uint8_t stopBits, uint8_t parity)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_set_format(obj->inst, dataBits, stopBits, parity);
}

static void uartPico_setflow(Uart_Handle* self,bool cts,bool rts)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_set_hw_flow(obj->inst, cts, rts);
}

static void uartPico_setIrqsEnabled(Uart_Handle* self,bool rxHasData,bool txNeedsData)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_set_irqs_enabled(obj->inst, rxHasData, txNeedsData);
}
//setup function

static bool uartPico_iswriteable(Uart_Handle* self)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    return uart_is_writable(obj->inst);
}

static bool uartPico_isReadable(Uart_Handle* self)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    return uart_is_readable(obj->inst);
}

static void uartPico_writeBlocking(Uart_Handle* self,const uint8_t *data, size_t length)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_write_blocking(obj->inst, data, length);
} 

static void uartPico_readBlocking(Uart_Handle* self,uint8_t *buffer, size_t length)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_read_blocking(obj->inst, buffer, length);
}
//Uart specific operations and aliases

static void uartPico_putc(Uart_Handle* self, char c)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_putc(obj->inst, c);
}

static void uartPico_putcRaw(Uart_Handle* self, char c)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_putc_raw(obj->inst, c);
}

static void uartPico_puts(Uart_Handle* self, const char *s)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_puts(obj->inst, s);
}

static char uartPico_getc(Uart_Handle* self)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    return uart_getc(obj->inst);
}
//en// en: assert break condition (TX held low) if true. Clear break condition if false.

static void uartPico_setBreak(Uart_Handle *self,bool en)
{
    Uart_object_t* obj=(Uart_object_t*)self;
    uart_set_break(obj->inst, en);
}

static void uartPico_defaultTxWaitBlock(Uart_Handle *self)
{
    uart_default_tx_wait_blocking();
}