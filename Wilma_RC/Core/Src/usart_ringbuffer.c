/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file    usart_ringbuffer.c
 * @brief   This file provides code for the configuration
 *          of the USART instances.
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 Grove City College
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/

#include <stdlib.h>
#include <stdbool.h>
#include "usart_ringbuffer.h"

#define RX_IT_BUFFER_SIZE 1
#define TX_IT_BUFFER_SIZE 1

__attribute__((weak)) UART_HandleTypeDef huart1;
__attribute__((weak)) UART_HandleTypeDef huart2;
__attribute__((weak)) UART_HandleTypeDef huart3;
__attribute__((weak)) UART_HandleTypeDef huart4;
__attribute__((weak)) UART_HandleTypeDef huart5;
__attribute__((weak)) UART_HandleTypeDef huart6;


UartRing_t huart1_ctx;
UartRing_t huart2_ctx;
UartRing_t huart3_ctx;
UartRing_t huart4_ctx;
UartRing_t huart5_ctx;
UartRing_t huart6_ctx;

uint8_t sTemp[MAX_LINE_SIZE];  // used in the macro print
uint16_t L_stemp;

static inline uint16_t RingNext(uint16_t idx, uint16_t size)
{
	idx++;
	return (idx >= size) ? 0 : idx;
}

void UART_ringbuffer_init(UartRing_t* uart, UART_HandleTypeDef* huart, uint16_t rx_size, uint16_t tx_size) {

	uart->huart = huart;
	uart->rx_size = rx_size;
	uart->tx_size = tx_size;

	uart->rx_buf = malloc(rx_size);
	uart->tx_buf = malloc(tx_size);
	memset(uart->rx_buf,0,rx_size);
	memset(uart->tx_buf,0,tx_size);

	uart->rx_in  = 0;
	uart->rx_out = 0;
	uart->tx_in  = 0;
	uart->tx_out = 0;

	uart->cmd_ready = 0;
	uart->tx_running = false;

	HAL_UART_Receive_IT(uart->huart, &(uart->rx_buf[uart->rx_in]), RX_IT_BUFFER_SIZE);

}

void UART_WriteNonBlocking(UartRing_t* uart, uint8_t* data, uint16_t len)
{
	for (uint16_t i = 0; i < len; i++)
	{
		uart->tx_buf[uart->tx_in] = data[i];
		uart->tx_in = RingNext(uart->tx_in, uart->tx_size);
	}

	__disable_irq();

	if (!uart->tx_running)
	{
		uart->tx_running = true;

		HAL_UART_Transmit_IT(
				uart->huart,
				&(uart->tx_buf[uart->tx_out]),
				1);

		uart->tx_out =
				RingNext(uart->tx_out, uart->tx_size);
	}

	__enable_irq();
}


static void UART_TxComplete(UartRing_t* uart)
{
	if (uart->tx_in != uart->tx_out)
	{
		HAL_UART_Transmit_IT(uart->huart, &uart->tx_buf[uart->tx_out], 1);

		uart->tx_out = RingNext(uart->tx_out, uart->tx_size);

		uart->tx_running = true;
	}
	else
	{
		uart->tx_running = false;
	}
}


void HAL_UART_TxCpltCallback(UART_HandleTypeDef* huart)
{
	if (huart == &huart2)
	{
		UART_TxComplete(&huart2_ctx);
	}
	else if (huart == &huart4)
	{
		UART_TxComplete(&huart4_ctx);
	}
	else if (huart == &huart1)
	{
		UART_TxComplete(&huart1_ctx);
	}
	else if (huart == &huart3)
	{
		UART_TxComplete(&huart3_ctx);
	}
	else if (huart == &huart5)
	{
		UART_TxComplete(&huart5_ctx);
	}
	else if (huart == &huart6)
	{
		UART_TxComplete(&huart6_ctx);
	}
}

static void UART_RxComplete(UartRing_t* uart)
{
	if (uart->rx_buf[uart->rx_in] == 0x0D) {
		uart->cmd_ready++;
	}

	if (uart->rx_buf[uart->rx_in] == 0x08) {
		if (uart->rx_in == 0) {                    // remove character
			uart->rx_in = uart->rx_size - 1;
		} else {
			uart->rx_in--;
		}
	} else {
		if (++uart->rx_in >= uart->rx_size) {
			uart->rx_in = 0;
		}
	}
	HAL_UART_Receive_IT(uart->huart, &(uart->rx_buf[uart->rx_in]), RX_IT_BUFFER_SIZE);
}


void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
	if (huart == &huart2)
	{
		UART_RxComplete(&huart2_ctx);
	}
	else if (huart == &huart4)
	{
		UART_RxComplete(&huart4_ctx);
	}
	else if (huart == &huart1)
	{
		UART_RxComplete(&huart1_ctx);
	}
	else if (huart == &huart3)
	{
		UART_RxComplete(&huart3_ctx);
	}
	else if (huart == &huart5)
	{
		UART_RxComplete(&huart5_ctx);
	}
	else if (huart == &huart6)
	{
		UART_RxComplete(&huart6_ctx);
	}
}

uint16_t UART_GetChar(UartRing_t* uart, uint8_t *chr) {
	uint16_t i = 0;
	__disable_irq();
	if (uart->rx_out != uart->rx_in) {
			chr[i++] = uart->rx_buf[uart->rx_out++];
			if (uart->rx_out >= uart->rx_size) {
				uart->rx_out = 0;
			}
		uart->rx_out++;
		if (uart->rx_out >= uart->rx_size) {
			uart->rx_out = 0;
		}
	}
	__enable_irq();
	return i;
}

uint16_t UART_GetLine(UartRing_t* uart, uint8_t *line, uint16_t line_size) {
	uint16_t i = 0;
	__disable_irq();
	if (uart->cmd_ready > 0) {
		if (uart->rx_out != uart->rx_in) {

			memset(line,0,line_size);  // clear line - helps with debugging
			while ((uart->rx_buf[uart->rx_out] != 0x0D) && (i < line_size)) {
				line[i++] = uart->rx_buf[uart->rx_out++];
				if (uart->rx_out >= uart->rx_size) {
					uart->rx_out = 0;
				}
			}

			uart->cmd_ready--;
			if (++uart->rx_out >= uart->rx_size) {
				uart->rx_out = 0;
			}
			if (uart->rx_buf[uart->rx_out] == 0x0A) {
				if (++uart->rx_out >= uart->rx_size) {
					uart->rx_out = 0;
				}
			}
		} else {
			// not possible so reset cmd_rdy
			uart->cmd_ready = 0;
			i = 0;
		}
	} else {
		i = 0;
	}
	__enable_irq();
	return i;
}




#if  0


void U2_Debug(uint16_t *rx_in, uint16_t *rx_out, uint16_t *tx_in,
		uint16_t *tx_out) {
	*rx_in = uart2_rx_in;
	*rx_out = uart2_rx_out;
	*tx_in = uart2_tx_in;
	*tx_out = uart2_tx_out;
}
void U4_Debug(uint16_t *rx_in, uint16_t *rx_out, uint16_t *tx_in,
		uint16_t *tx_out) {
	*rx_in = uart4_rx_in;
	*rx_out = uart4_rx_out;
	*tx_in = uart4_tx_in;
	*tx_out = uart4_tx_out;
}

void U4_Debug_full(uint16_t *rx_in, uint16_t *rx_out, uint16_t *tx_in,
		uint16_t *tx_out, uint8_t N_rx_buf, uint8_t *rx_buf, uint8_t N_tx_buf,
		uint8_t *tx_buf) {
	*rx_in = uart4_rx_in;
	*rx_out = uart4_rx_out;
	*tx_in = uart4_tx_in;
	*tx_out = uart4_tx_out;
	memcpy(rx_buf, uart4_rx, N_rx_buf);
	memcpy(tx_buf, uart4_tx, N_tx_buf);
}

#endif

