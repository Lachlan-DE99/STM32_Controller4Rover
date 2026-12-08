#ifndef __HC12_H
#define __HC12_H

#include <stdint.h>
#include <string.h>
#include <stdbool.h>          // add this
#include <stdio.h>
#include "usart.h"
#include "usart_ringbuffer.h"

#define DEBUG_HC12  0


// === USER CONFIGURABLE DEFINES ===

typedef struct
{
    UART_HandleTypeDef *huart;
    UartRing_t *huart_ctx;

    GPIO_TypeDef *SET_GP_port;
    uint32_t SET_GPIO_pin;

} HC12_t;

extern HC12_t HC12_U1;
extern HC12_t HC12_U2;
extern HC12_t HC12_U3;
extern HC12_t HC12_U4;
extern HC12_t HC12_U5;
extern HC12_t HC12_U6;

// === PUBLIC API ===
uint8_t HC12_init(HC12_t *HC12, UartRing_t *huart_ctx, GPIO_TypeDef *GP_port, uint32_t GPIO_pin);
void HC12_EnterAT(HC12_t *HC12);
void HC12_ExitAT(HC12_t *HC12);
HAL_StatusTypeDef HC12_SendAT(HC12_t *HC12, const char *cmd, char *response, uint16_t maxlen);
HAL_StatusTypeDef HC12_SendLine(HC12_t *HC12, const char *line);
HAL_StatusTypeDef HC12_Check(HC12_t *hc12);
void HC12_Proc(HC12_t *hc12);

uint16_t HC12_WaitForResp(HC12_t *hc12, char *response, uint16_t maxlen);
extern bool tt_control;
#endif // __HC12_H
