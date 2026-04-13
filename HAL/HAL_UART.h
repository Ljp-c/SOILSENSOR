#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#ifndef HAL_UART_H
#define HAL_UART_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum
{
    UART_PORT_1 = 0,
    UART_PORT_2,
    UART_PORT_3,
    UART_PORT_4,
    UART_PORT_5,
    UART_PORT_6,
    UART_PORT_7,
    UART_PORT_8
} UartPort;

typedef enum
{
    HAL_UART_STATUS_OK = 0,
    HAL_UART_STATUS_INVALID_ARG,
    HAL_UART_STATUS_NOT_SUPPORTED,
    HAL_UART_STATUS_NOT_READY,
    HAL_UART_STATUS_TIMEOUT,
    HAL_UART_STATUS_ERROR
} HAL_UART_Status;

typedef enum
{
    HAL_UART_PARITY_NONE = 0,
    HAL_UART_PARITY_EVEN,
    HAL_UART_PARITY_ODD
} HAL_UART_Parity;

typedef enum
{
    HAL_UART_STATE_RESET = 0,
    HAL_UART_STATE_READY,
    HAL_UART_STATE_BUSY_TX,
    HAL_UART_STATE_BUSY_RX,
    HAL_UART_STATE_ERROR
} HAL_UART_State;

typedef uint32_t HAL_UART_Error;

#define HAL_UART_ERROR_NONE           0x00000000u
#define HAL_UART_ERROR_INVALID_PARAM  0x00000001u
#define HAL_UART_ERROR_TIMEOUT        0x00000002u
#define HAL_UART_ERROR_IO             0x00000004u
#define HAL_UART_ERROR_NOT_SUPPORTED  0x00000008u

typedef struct
{
    uint32_t baudrate;
    uint8_t data_bits;
    uint8_t stop_bits;
    HAL_UART_Parity parity;
    bool cts_enable;
    bool rts_enable;
    int8_t tx_pin;
    int8_t rx_pin;
    int8_t cts_pin;
    int8_t rts_pin;
} HAL_UART_Config;

typedef struct HAL_UART_Object HAL_UART_Handle;

typedef struct HAL_UART_Interface
{
    HAL_UART_Status (*init)(HAL_UART_Handle *self, const HAL_UART_Config *config);
    HAL_UART_Status (*deinit)(HAL_UART_Handle *self);
    HAL_UART_Status (*set_baudrate)(HAL_UART_Handle *self, uint32_t baudrate);
    HAL_UART_Status (*set_format)(HAL_UART_Handle *self, uint8_t data_bits, uint8_t stop_bits, HAL_UART_Parity parity);
    HAL_UART_Status (*set_flow_control)(HAL_UART_Handle *self, bool cts_enable, bool rts_enable);
    HAL_UART_Status (*write)(HAL_UART_Handle *self, const uint8_t *data, size_t length);
    HAL_UART_Status (*read)(HAL_UART_Handle *self, uint8_t *buffer, size_t length, uint32_t timeout_ms);
    bool (*is_writable)(HAL_UART_Handle *self);
    bool (*is_readable)(HAL_UART_Handle *self);
    HAL_UART_Status (*putc)(HAL_UART_Handle *self, uint8_t c);
    HAL_UART_Status (*getc)(HAL_UART_Handle *self, uint8_t *c);
    HAL_UART_State (*get_state)(HAL_UART_Handle *self);
    HAL_UART_Error (*get_error)(HAL_UART_Handle *self);
} HAL_UART_Interface;

HAL_UART_Handle *HAL_UART_Create(UartPort port);
void HAL_UART_GetDefaultConfig(HAL_UART_Config *config);

HAL_UART_Status HAL_UART_Init(HAL_UART_Handle *self, const HAL_UART_Config *config);
HAL_UART_Status HAL_UART_Deinit(HAL_UART_Handle *self);
HAL_UART_Status HAL_UART_SetBaudrate(HAL_UART_Handle *self, uint32_t baudrate);
HAL_UART_Status HAL_UART_SetFormat(HAL_UART_Handle *self, uint8_t data_bits, uint8_t stop_bits, HAL_UART_Parity parity);
HAL_UART_Status HAL_UART_SetFlowControl(HAL_UART_Handle *self, bool cts_enable, bool rts_enable);
HAL_UART_Status HAL_UART_Write(HAL_UART_Handle *self, const uint8_t *data, size_t length);
HAL_UART_Status HAL_UART_Read(HAL_UART_Handle *self, uint8_t *buffer, size_t length, uint32_t timeout_ms);
bool HAL_UART_IsWritable(HAL_UART_Handle *self);
bool HAL_UART_IsReadable(HAL_UART_Handle *self);
HAL_UART_Status HAL_UART_Putc(HAL_UART_Handle *self, uint8_t c);
HAL_UART_Status HAL_UART_Getc(HAL_UART_Handle *self, uint8_t *c);
HAL_UART_State HAL_UART_GetState(HAL_UART_Handle *self);
HAL_UART_Error HAL_UART_GetError(HAL_UART_Handle *self);

#ifdef __cplusplus
}
#endif

#endif

typedef enum
{
    LIU_UART_HWCONTROL_NONE,
    LIU_UART_HWCONTROL_RTS,
    LIU_UART_HWCONTROL_CTS,
    LIU_UART_HWCONTROL_RTS_CTS
}LIU_UART_HardwareFlowControl;

typedef enum
{
    LIU_UART_OVERSAMPLING_16,
    LIU_UART_OVERSAMPLING_8
}LIU_UART_Oversampling; 


typedef enum
{
LIU_UART_STATE_DisABLE,
LIU_UART_STATE_EnABLE,

}LIU_UART_State;

typedef enum
{
LIU_UART_LINBREAKDETECTLENGTH_10B,
LIU_UART_LINBREAKDETECTLENGTH_11B

}LIU_UART_LIN_Break_Detection_Length;   

typedef enum
{
    LIU_UART_WAKEUPMETHOD_IDLELINE,
    LIU_UART_WAKEUPMETHOD_ADDRESSMARK
}LIU_UART_WakeUpMethod;

typedef enum
{
    LIU_UART_STATE_RESET,
    LIU_UART_STATE_READY,
    LIU_UART_STATE_BUSY,
    LIU_UART_STATE_BUSY_TX,
    LIU_UART_STATE_BUSY_RX,
    LIU_UART_STATE_BUSY_TX_RX,
    LIU_UART_STATE_TIMEOUT,
    LIU_UART_STATE_ERROR
}LIU_UART_StateTypeDef;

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