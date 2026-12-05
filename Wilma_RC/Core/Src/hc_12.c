
#include "stm32f4xx_hal.h"
#include "hc_12.h"
#include "usart.h"
#include "usart_ringbuffer.h"

HC12_t HC12_U1;
HC12_t HC12_U2;
HC12_t HC12_U3;
HC12_t HC12_U4;
HC12_t HC12_U5;
HC12_t HC12_U6;

#define HC12_PING_TIME 10000L

uint8_t HC12_init(HC12_t *hc12, UartRing_t *huart_ctx, GPIO_TypeDef *GP_port, uint32_t GPIO_pin)
{
	hc12->SET_GP_port = GP_port;
	hc12->SET_GPIO_pin  = GPIO_pin;

	hc12->huart_ctx = huart_ctx;

	return HC12_Check(hc12);
}

void HC12_Proc(HC12_t *hc12)
{
	static uint32_t t_ping = 0;
//	char response[64];
//	uint8_t resp;

	/* initialize t_ping on first pass */
	if (t_ping == 0) {
		t_ping = HAL_GetTick();
	}

	if (HAL_GetTick() > t_ping) {
		t_ping += HC12_PING_TIME;
//		HC12_SendLine(hc12, "Ping\r\n");
//		print("Ping!\r\n");
	}
}

void HC12_EnterAT(HC12_t *hc12)
{
	HAL_GPIO_WritePin(hc12->SET_GP_port, hc12->SET_GPIO_pin, GPIO_PIN_RESET);
	HAL_Delay(50);
}

void HC12_ExitAT(HC12_t *hc12)
{
	HAL_GPIO_WritePin(hc12->SET_GP_port, hc12->SET_GPIO_pin, GPIO_PIN_SET);
	HAL_Delay(80);
}

HAL_StatusTypeDef HC12_WaitForResp(HC12_t *hc12, char *response, uint16_t maxlen)
{
	uint16_t resp;
	uint8_t i_cntdwn;

	i_cntdwn = 0;
	do {
		resp = UART_GetLine(hc12->huart_ctx, (uint8_t *)response, maxlen);
		HAL_Delay(10);
	} while ((resp == 0) && (i_cntdwn++ < 100));

	return resp;
}

HAL_StatusTypeDef HC12_SendLine(HC12_t *hc12, const char *Line)
{
	uint32_t L_stmp;
	uint8_t  stmp[64];

	L_stmp = snprintf((char *)stmp,64,"%s\r",Line);
	UART_WriteNonBlocking(hc12->huart_ctx, stmp, L_stmp);

	return 0;
}


HAL_StatusTypeDef HC12_SendAT(HC12_t *hc12, const char *cmd, char *response, uint16_t maxlen)
{
	uint32_t L_stmp;
	uint8_t  stmp[64];
	uint16_t resp;
	uint8_t i_cntdwn;

	HC12_EnterAT(hc12);

	L_stmp = snprintf((char *)stmp,64,"%s\r\n",cmd);
	UART_WriteNonBlocking(hc12->huart_ctx , stmp,L_stmp);

	HAL_Delay(200);

	resp = 0;
	if ((maxlen > 0)&&(response != NULL)) {
		i_cntdwn = 0;
		do {
			resp = UART_GetLine(hc12->huart_ctx, (uint8_t *)response, maxlen);
			HAL_Delay(10);
		} while ((resp == 0) && (i_cntdwn++ < 100));
	}
	HC12_ExitAT(hc12);

	return resp;
}

HAL_StatusTypeDef HC12_Check(HC12_t *hc12)
{
	uint8_t rp;
	char response[64];

	rp = HC12_SendAT(hc12, "AT", response, sizeof(response)); //insetad of 64 use sizeof(response)
	print("H12 init err: rp: %d resp: %s\r\n", rp, response);

	if ((rp != 2)||(strcmp("OK",response)!=0)) {
		print("H12 init err: rp: %d resp: %s\r\n", rp, response);
		return HAL_ERROR;
	}

	rp = HC12_SendAT(hc12, "AT+B9600", response, 64);

	if ((rp != 8)||(strcmp("OK+B9600",response)!=0)) {
		print("H12 init err: rp: %d resp: %s\r\n", rp, response);
		return HAL_ERROR;
	}

	rp = HC12_SendAT(hc12, "AT+C011", response, 64);

	if ((rp != 7)||(strcmp("OK+C011",response)!=0)) {
		print("H12 init err: rp: %d resp: %s\r\n", rp, response);
		return HAL_ERROR;
	}
	if (HC12_SendAT(hc12, "AT", response, sizeof(response)) == 0 ||
	    strstr(response, "OK") == NULL) {
	    return HAL_ERROR;
	}

	return HAL_OK;
}


