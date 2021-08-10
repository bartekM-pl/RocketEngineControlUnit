/*
 * SX1262_hal.c
 *
 *  Created on: 22 maj 2019
 *      Author: b.moczala
 */
#include "MKL27Z4.h"
#include "utils.h"
#include "SPI.h"
#include "fsl_gpio.h"
#include "pin_mux.h"
#include "sx126x_hal.h"

void SX126X_SPICS(uint8_t value){
	if(value) GPIO_PortClear(BOARD_INITPINS_LORA_CS_GPIO, 1<<BOARD_INITPINS_LORA_CS_PIN);
	else 	  GPIO_PortSet(BOARD_INITPINS_LORA_CS_GPIO, 1<<BOARD_INITPINS_LORA_CS_PIN);
}

void SX126X_SPItransfer(uint8_t * buf_out, uint8_t * buf_in, uint16_t length){
	SPI_Master_RW(buf_out, buf_in, length);
}

uint32_t SX126X_getBUSY() {
	return GPIO_PinRead(BOARD_INITPINS_LORA_BUSY_GPIO, BOARD_INITPINS_LORA_BUSY_PIN);
}

void SX126X_checkBusy() {
	uint8_t busy_timeout_cnt;
	busy_timeout_cnt = 0;

	while (SX126X_getBUSY()) {
		delay_ms(1);
		busy_timeout_cnt++;

		if (busy_timeout_cnt > 10){ //wait 5mS for busy to complete
			busy_timeout_cnt = 0;
			//printf(F("ERROR - Busy Timeout!"));
			//resetDevice();          //reset device
			//setStandby(MODE_STDBY_RC);
			//config();               //re-run saved config
			break;
		}
	}
}

void SX126X_writeCommand(uint8_t Opcode, uint8_t *buffer, uint16_t size) {
	SX126X_checkBusy();

	uint8_t buf_out[1] = { Opcode };
	SX126X_SPICS(1);
	SX126X_SPItransfer(buf_out, buf_out, 1);
	SX126X_SPItransfer(buffer, buffer, size);
	SX126X_SPICS(0);

	if (Opcode != 0x84) {
		SX126X_checkBusy();
	}
}


sx126x_hal_status_t sx126x_hal_read(const void* context, const uint8_t *command, const uint16_t command_length,
                                     uint8_t *data, const uint16_t data_length) {
	SX126X_SPICS(0);
	SX126X_checkBusy();
	SX126X_SPICS(1);

	memset(data, 0xFF, data_length);
	SX126X_SPItransfer(command, NULL, command_length);
	SX126X_SPItransfer(data, data, data_length);

	SX126X_SPICS(0);
	return 0;
}
 
sx126x_hal_status_t sx126x_hal_write(const void* context, const uint8_t *command, const uint16_t command_length,
									  const uint8_t *data, const uint16_t data_length) {
	SX126X_SPICS(0);
	SX126X_checkBusy();
	SX126X_SPICS(1);

	uint16_t res;
	SX126X_SPItransfer(command, NULL, command_length);
	SX126X_SPItransfer(data, NULL, data_length);

	SX126X_SPICS(0);
	return 0;
}		

sx126x_hal_status_t sx126x_hal_reset( const void* context ){
	delay_ms(10);
	GPIO_PortClear(BOARD_INITPINS_LORA_RST_GPIO, 1<<BOARD_INITPINS_LORA_RST_PIN);
	delay_ms(20);
	GPIO_PortSet(BOARD_INITPINS_LORA_RST_GPIO, 1<<BOARD_INITPINS_LORA_RST_PIN);
	delay_ms(10);

	return 0;
}			  

sx126x_hal_status_t sx126x_hal_wakeup( const void* context ){
	SX126X_SPICS(1);
	delay_ms(1);
	SX126X_SPICS(0);
	delay_ms(1);

	return 0;
}







