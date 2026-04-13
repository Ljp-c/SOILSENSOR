#include "HAL_UART.h"

#include "hardware/gpio.h"
#include "hardware/uart.h"
#include "pico/stdlib.h"

struct HAL_UART_Object
{
    const HAL_UART_Interface *vtable;
    uart_inst_t *inst;
    HAL_UART_Config config;
    HAL_UART_State state;
    HAL_UART_Error error;
    bool initialized;
};

static HAL_UART_Status uart_pico_init(HAL_UART_Handle *self, const HAL_UART_Config *config);
static HAL_UART_Status uart_pico_deinit(HAL_UART_Handle *self);
static HAL_UART_Status uart_pico_set_baudrate(HAL_UART_Handle *self, uint32_t baudrate);
static HAL_UART_Status uart_pico_set_format(HAL_UART_Handle *self, uint8_t data_bits, uint8_t stop_bits, HAL_UART_Parity parity);
static HAL_UART_Status uart_pico_set_flow_control(HAL_UART_Handle *self, bool cts_enable, bool rts_enable);
static HAL_UART_Status uart_pico_write(HAL_UART_Handle *self, const uint8_t *data, size_t length);
static HAL_UART_Status uart_pico_read(HAL_UART_Handle *self, uint8_t *buffer, size_t length, uint32_t timeout_ms);
static bool uart_pico_is_writable(HAL_UART_Handle *self);
static bool uart_pico_is_readable(HAL_UART_Handle *self);
static HAL_UART_Status uart_pico_putc(HAL_UART_Handle *self, uint8_t c);
static HAL_UART_Status uart_pico_getc(HAL_UART_Handle *self, uint8_t *c);
static HAL_UART_State uart_pico_get_state(HAL_UART_Handle *self);
static HAL_UART_Error uart_pico_get_error(HAL_UART_Handle *self);

static const HAL_UART_Interface uart_pico_vtable = {
    .init = uart_pico_init,
    .deinit = uart_pico_deinit,
    .set_baudrate = uart_pico_set_baudrate,
    .set_format = uart_pico_set_format,
    .set_flow_control = uart_pico_set_flow_control,
    .write = uart_pico_write,
    .read = uart_pico_read,
    .is_writable = uart_pico_is_writable,
    .is_readable = uart_pico_is_readable,
    .putc = uart_pico_putc,
    .getc = uart_pico_getc,
    .get_state = uart_pico_get_state,
    .get_error = uart_pico_get_error,
};

static HAL_UART_Handle uart0_obj = {
    .vtable = &uart_pico_vtable,
    .inst = NULL,
    .state = HAL_UART_STATE_RESET,
    .error = HAL_UART_ERROR_NONE,
    .initialized = false,
};

static HAL_UART_Handle uart1_obj = {
    .vtable = &uart_pico_vtable,
    .inst = NULL,
    .state = HAL_UART_STATE_RESET,
    .error = HAL_UART_ERROR_NONE,
    .initialized = false,
};

static bool uart_handle_valid(const HAL_UART_Handle *self)
{
    return (self != NULL) && (self->vtable != NULL) && (self->inst != NULL);
}

static HAL_UART_Status map_parity(HAL_UART_Parity parity, uart_parity_t *pico_parity)
{
    if (pico_parity == NULL)
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    switch (parity)
    {
    case HAL_UART_PARITY_NONE:
        *pico_parity = UART_PARITY_NONE;
        return HAL_UART_STATUS_OK;
    case HAL_UART_PARITY_EVEN:
        *pico_parity = UART_PARITY_EVEN;
        return HAL_UART_STATUS_OK;
    case HAL_UART_PARITY_ODD:
        *pico_parity = UART_PARITY_ODD;
        return HAL_UART_STATUS_OK;
    default:
        return HAL_UART_STATUS_NOT_SUPPORTED;
    }
}

static void apply_pin_if_valid(int8_t pin)
{
    if (pin >= 0)
    {
        gpio_set_function((uint)pin, GPIO_FUNC_UART);
    }
}

HAL_UART_Handle *HAL_UART_Create(UartPort port)
{
    HAL_UART_Handle *obj = NULL;

    switch (port)
    {
    case UART_PORT_1:
        obj = &uart0_obj;
        obj->inst = uart0;
        break;
    case UART_PORT_2:
        obj = &uart1_obj;
        obj->inst = uart1;
        break;
    default:
        return NULL;
    }

    obj->vtable = &uart_pico_vtable;
    obj->state = HAL_UART_STATE_RESET;
    obj->error = HAL_UART_ERROR_NONE;
    obj->initialized = false;
    return obj;
}

void HAL_UART_GetDefaultConfig(HAL_UART_Config *config)
{
    if (config == NULL)
    {
        return;
    }

    config->baudrate = 9600u;
    config->data_bits = 8u;
    config->stop_bits = 1u;
    config->parity = HAL_UART_PARITY_NONE;
    config->cts_enable = false;
    config->rts_enable = false;
    config->tx_pin = -1;
    config->rx_pin = -1;
    config->cts_pin = -1;
    config->rts_pin = -1;
}

static HAL_UART_Status uart_pico_init(HAL_UART_Handle *self, const HAL_UART_Config *config)
{
    HAL_UART_Status status = HAL_UART_STATUS_OK;

    if (!uart_handle_valid(self) || (config == NULL) || (config->baudrate == 0u))
    {
        if (self != NULL)
        {
            self->error = HAL_UART_ERROR_INVALID_PARAM;
            self->state = HAL_UART_STATE_ERROR;
        }
        return HAL_UART_STATUS_INVALID_ARG;
    }

    if ((config->data_bits < 5u) || (config->data_bits > 8u) || ((config->stop_bits != 1u) && (config->stop_bits != 2u)))
    {
        self->error = HAL_UART_ERROR_INVALID_PARAM;
        self->state = HAL_UART_STATE_ERROR;
        return HAL_UART_STATUS_NOT_SUPPORTED;
    }

    (void)uart_init(self->inst, config->baudrate);

    status = uart_pico_set_format(self, config->data_bits, config->stop_bits, config->parity);
    if (status != HAL_UART_STATUS_OK)
    {
        uart_deinit(self->inst);
        return status;
    }

    status = uart_pico_set_flow_control(self, config->cts_enable, config->rts_enable);
    if (status != HAL_UART_STATUS_OK)
    {
        uart_deinit(self->inst);
        return status;
    }

    apply_pin_if_valid(config->tx_pin);
    apply_pin_if_valid(config->rx_pin);

    if (config->cts_enable)
    {
        apply_pin_if_valid(config->cts_pin);
    }
    if (config->rts_enable)
    {
        apply_pin_if_valid(config->rts_pin);
    }

    self->config = *config;
    self->state = HAL_UART_STATE_READY;
    self->error = HAL_UART_ERROR_NONE;
    self->initialized = true;
    return HAL_UART_STATUS_OK;
}

static HAL_UART_Status uart_pico_deinit(HAL_UART_Handle *self)
{
    if (!uart_handle_valid(self))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    if (self->initialized)
    {
        uart_deinit(self->inst);
    }

    self->initialized = false;
    self->state = HAL_UART_STATE_RESET;
    self->error = HAL_UART_ERROR_NONE;
    return HAL_UART_STATUS_OK;
}

static HAL_UART_Status uart_pico_set_baudrate(HAL_UART_Handle *self, uint32_t baudrate)
{
    if (!uart_handle_valid(self) || !self->initialized || (baudrate == 0u))
    {
        if (self != NULL)
        {
            self->error = HAL_UART_ERROR_INVALID_PARAM;
        }
        return HAL_UART_STATUS_INVALID_ARG;
    }

    (void)uart_set_baudrate(self->inst, baudrate);
    self->config.baudrate = baudrate;
    self->error = HAL_UART_ERROR_NONE;
    return HAL_UART_STATUS_OK;
}

static HAL_UART_Status uart_pico_set_format(HAL_UART_Handle *self, uint8_t data_bits, uint8_t stop_bits, HAL_UART_Parity parity)
{
    uart_parity_t pico_parity;
    HAL_UART_Status map_status;

    if (!uart_handle_valid(self))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    if ((data_bits < 5u) || (data_bits > 8u) || ((stop_bits != 1u) && (stop_bits != 2u)))
    {
        self->error = HAL_UART_ERROR_INVALID_PARAM;
        return HAL_UART_STATUS_NOT_SUPPORTED;
    }

    map_status = map_parity(parity, &pico_parity);
    if (map_status != HAL_UART_STATUS_OK)
    {
        self->error = HAL_UART_ERROR_NOT_SUPPORTED;
        return map_status;
    }

    uart_set_format(self->inst, (uint)data_bits, (uint)stop_bits, pico_parity);
    self->config.data_bits = data_bits;
    self->config.stop_bits = stop_bits;
    self->config.parity = parity;
    self->error = HAL_UART_ERROR_NONE;
    return HAL_UART_STATUS_OK;
}

static HAL_UART_Status uart_pico_set_flow_control(HAL_UART_Handle *self, bool cts_enable, bool rts_enable)
{
    if (!uart_handle_valid(self))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    uart_set_hw_flow(self->inst, cts_enable, rts_enable);
    self->config.cts_enable = cts_enable;
    self->config.rts_enable = rts_enable;
    self->error = HAL_UART_ERROR_NONE;
    return HAL_UART_STATUS_OK;
}

static HAL_UART_Status uart_pico_write(HAL_UART_Handle *self, const uint8_t *data, size_t length)
{
    if (!uart_handle_valid(self) || !self->initialized || ((data == NULL) && (length > 0u)))
    {
        if (self != NULL)
        {
            self->error = HAL_UART_ERROR_INVALID_PARAM;
        }
        return HAL_UART_STATUS_INVALID_ARG;
    }

    if (length == 0u)
    {
        return HAL_UART_STATUS_OK;
    }

    self->state = HAL_UART_STATE_BUSY_TX;
    uart_write_blocking(self->inst, data, length);
    self->state = HAL_UART_STATE_READY;
    self->error = HAL_UART_ERROR_NONE;
    return HAL_UART_STATUS_OK;
}

static HAL_UART_Status uart_pico_read(HAL_UART_Handle *self, uint8_t *buffer, size_t length, uint32_t timeout_ms)
{
    size_t read_count = 0u;
    uint64_t start_ms;

    if (!uart_handle_valid(self) || !self->initialized || ((buffer == NULL) && (length > 0u)))
    {
        if (self != NULL)
        {
            self->error = HAL_UART_ERROR_INVALID_PARAM;
        }
        return HAL_UART_STATUS_INVALID_ARG;
    }

    if (length == 0u)
    {
        return HAL_UART_STATUS_OK;
    }

    self->state = HAL_UART_STATE_BUSY_RX;
    start_ms = to_ms_since_boot(get_absolute_time());

    while (read_count < length)
    {
        if (uart_is_readable(self->inst))
        {
            buffer[read_count] = uart_getc(self->inst);
            read_count++;
            continue;
        }

        if (timeout_ms == 0u)
        {
            self->state = HAL_UART_STATE_READY;
            self->error = HAL_UART_ERROR_TIMEOUT;
            return HAL_UART_STATUS_TIMEOUT;
        }

        if ((to_ms_since_boot(get_absolute_time()) - start_ms) >= timeout_ms)
        {
            self->state = HAL_UART_STATE_READY;
            self->error = HAL_UART_ERROR_TIMEOUT;
            return HAL_UART_STATUS_TIMEOUT;
        }

        tight_loop_contents();
    }

    self->state = HAL_UART_STATE_READY;
    self->error = HAL_UART_ERROR_NONE;
    return HAL_UART_STATUS_OK;
}

static bool uart_pico_is_writable(HAL_UART_Handle *self)
{
    if (!uart_handle_valid(self) || !self->initialized)
    {
        return false;
    }

    return uart_is_writable(self->inst);
}

static bool uart_pico_is_readable(HAL_UART_Handle *self)
{
    if (!uart_handle_valid(self) || !self->initialized)
    {
        return false;
    }

    return uart_is_readable(self->inst);
}

static HAL_UART_Status uart_pico_putc(HAL_UART_Handle *self, uint8_t c)
{
    if (!uart_handle_valid(self) || !self->initialized)
    {
        if (self != NULL)
        {
            self->error = HAL_UART_ERROR_INVALID_PARAM;
        }
        return HAL_UART_STATUS_INVALID_ARG;
    }

    self->state = HAL_UART_STATE_BUSY_TX;
    uart_putc(self->inst, c);
    self->state = HAL_UART_STATE_READY;
    self->error = HAL_UART_ERROR_NONE;
    return HAL_UART_STATUS_OK;
}

static HAL_UART_Status uart_pico_getc(HAL_UART_Handle *self, uint8_t *c)
{
    if (!uart_handle_valid(self) || !self->initialized || (c == NULL))
    {
        if (self != NULL)
        {
            self->error = HAL_UART_ERROR_INVALID_PARAM;
        }
        return HAL_UART_STATUS_INVALID_ARG;
    }

    if (!uart_is_readable(self->inst))
    {
        return HAL_UART_STATUS_NOT_READY;
    }

    self->state = HAL_UART_STATE_BUSY_RX;
    *c = uart_getc(self->inst);
    self->state = HAL_UART_STATE_READY;
    self->error = HAL_UART_ERROR_NONE;
    return HAL_UART_STATUS_OK;
}

static HAL_UART_State uart_pico_get_state(HAL_UART_Handle *self)
{
    if (self == NULL)
    {
        return HAL_UART_STATE_ERROR;
    }

    return self->state;
}

static HAL_UART_Error uart_pico_get_error(HAL_UART_Handle *self)
{
    if (self == NULL)
    {
        return HAL_UART_ERROR_INVALID_PARAM;
    }

    return self->error;
}

HAL_UART_Status HAL_UART_Init(HAL_UART_Handle *self, const HAL_UART_Config *config)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->init == NULL))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    return self->vtable->init(self, config);
}

HAL_UART_Status HAL_UART_Deinit(HAL_UART_Handle *self)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->deinit == NULL))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    return self->vtable->deinit(self);
}

HAL_UART_Status HAL_UART_SetBaudrate(HAL_UART_Handle *self, uint32_t baudrate)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->set_baudrate == NULL))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    return self->vtable->set_baudrate(self, baudrate);
}

HAL_UART_Status HAL_UART_SetFormat(HAL_UART_Handle *self, uint8_t data_bits, uint8_t stop_bits, HAL_UART_Parity parity)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->set_format == NULL))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    return self->vtable->set_format(self, data_bits, stop_bits, parity);
}

HAL_UART_Status HAL_UART_SetFlowControl(HAL_UART_Handle *self, bool cts_enable, bool rts_enable)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->set_flow_control == NULL))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    return self->vtable->set_flow_control(self, cts_enable, rts_enable);
}

HAL_UART_Status HAL_UART_Write(HAL_UART_Handle *self, const uint8_t *data, size_t length)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->write == NULL))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    return self->vtable->write(self, data, length);
}

HAL_UART_Status HAL_UART_Read(HAL_UART_Handle *self, uint8_t *buffer, size_t length, uint32_t timeout_ms)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->read == NULL))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    return self->vtable->read(self, buffer, length, timeout_ms);
}

bool HAL_UART_IsWritable(HAL_UART_Handle *self)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->is_writable == NULL))
    {
        return false;
    }

    return self->vtable->is_writable(self);
}

bool HAL_UART_IsReadable(HAL_UART_Handle *self)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->is_readable == NULL))
    {
        return false;
    }

    return self->vtable->is_readable(self);
}

HAL_UART_Status HAL_UART_Putc(HAL_UART_Handle *self, uint8_t c)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->putc == NULL))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    return self->vtable->putc(self, c);
}

HAL_UART_Status HAL_UART_Getc(HAL_UART_Handle *self, uint8_t *c)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->getc == NULL))
    {
        return HAL_UART_STATUS_INVALID_ARG;
    }

    return self->vtable->getc(self, c);
}

HAL_UART_State HAL_UART_GetState(HAL_UART_Handle *self)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->get_state == NULL))
    {
        return HAL_UART_STATE_ERROR;
    }

    return self->vtable->get_state(self);
}

HAL_UART_Error HAL_UART_GetError(HAL_UART_Handle *self)
{
    if ((self == NULL) || (self->vtable == NULL) || (self->vtable->get_error == NULL))
    {
        return HAL_UART_ERROR_INVALID_PARAM;
    }

    return self->vtable->get_error(self);
}