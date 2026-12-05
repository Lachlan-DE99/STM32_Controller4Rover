/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart_ringbuffer.h
  * @brief   This file contains all the function prototypes for
  *          the usart_ringbuffer.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USART_RINGBUFFER_H__
#define __USART_RINGBUFFER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>

#define MAX_RESP_SIZE      1024
#define MAX_LINE_SIZE      1024

typedef struct
{
    UART_HandleTypeDef *huart;

    uint8_t *rx_buf;
    uint8_t *tx_buf;

    uint16_t rx_size;
    uint16_t tx_size;

    volatile uint16_t rx_in;
    volatile uint16_t rx_out;
    volatile uint16_t tx_in;
    volatile uint16_t tx_out;

    volatile uint8_t cmd_ready;
    volatile uint8_t tx_running;
} UartRing_t;

extern UartRing_t huart1_ctx;
extern UartRing_t huart2_ctx;
extern UartRing_t huart3_ctx;
extern UartRing_t huart4_ctx;
extern UartRing_t huart5_ctx;
extern UartRing_t huart6_ctx;

void UART_ringbuffer_init(UartRing_t *uart_rb, UART_HandleTypeDef* huart, uint16_t rx_size, uint16_t tx_size);

void UART_WriteNonBlocking(UartRing_t* uart, uint8_t* data, uint16_t len);

uint16_t UART_GetChar(UartRing_t* uart, uint8_t *chr);
uint16_t UART_GetLine(UartRing_t* uart, uint8_t *line, uint16_t line_size);

extern uint8_t sTemp[MAX_LINE_SIZE];  // used in the macro print
extern uint16_t L_stemp;
#define print(format, ...) L_stemp = snprintf((char *)sTemp, MAX_LINE_SIZE,format, ##__VA_ARGS__); UART_WriteNonBlocking(&huart2_ctx, sTemp, L_stemp);


#endif /* __USART_RINGBUFFER_H__ */

