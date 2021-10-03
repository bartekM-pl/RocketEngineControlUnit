/*
 * lora.c
 *
 *  Created on: 5 paź 2020
 *      Author: bartek
 */


#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "fsl_gpio.h"
#include "lora/sx126x.h"
#include "lora/sx126x_hal.h"
#include "utils.h"
//#include "LPS25HB.h"
//#include "gps.h"
#include "TeleMetry.h"
#include "TeleCommand.h"
#include "lora.h"

#define LORA_TX_POWER 10

static uint32_t packet_counter = 0;
static uint8_t TXslot_status = 0;

void LORA_ON(){
	//GPIO_PinWrite(GPIOC, 2, 1);
}

void LORA_OFF(){
	//GPIO_PinWrite(GPIOC, 2, 0);
}

bool SX126X_begin() {

	sx126x_hal_reset(0);
	//if (SX126X_checkDevice()) {
	//	return true;
	//}

	return false;
}

void LORA_setupLoRaTX(uint32_t frequency, int32_t offset, uint8_t modParam1,
	uint8_t modParam2, uint8_t modParam3, uint8_t modParam4, uint8_t device) {
	sx126x_set_standby(0, SX126X_STANDBY_CFG_RC);
	sx126x_set_reg_mode(0, SX126X_REG_MODE_DCDC);

	sx126x_pa_cfg_params_t sx126x_pa_cfg_params_d;
	sx126x_pa_cfg_params_d.pa_duty_cycle = 0x04;
	sx126x_pa_cfg_params_d.hp_max 	  	 = 0x07;
	sx126x_pa_cfg_params_d.device_sel 	 = 0x00;
	sx126x_pa_cfg_params_d.pa_lut 	  	 = 0x01;
	sx126x_set_pa_cfg(0, &sx126x_pa_cfg_params_d);

	sx126x_set_dio3_as_tcxo_ctrl(0, SX126X_TCXO_CTRL_3_3V, 100); delay_ms(5);
	sx126x_cal(0, SX126X_CAL_ALL);	//is required after setting TCXO
	sx126x_cal_img(0, frequency);
	sx126x_set_dio2_as_rf_sw_ctrl(0, true);
	sx126x_set_pkt_type(0, SX126X_PKT_TYPE_LORA);
	sx126x_set_rf_freq(0, frequency);

	sx126x_mod_params_lora_t sx126x_mod_params_lora_d;
	sx126x_mod_params_lora_d.bw   = modParam2;
	sx126x_mod_params_lora_d.cr   = modParam3;
	sx126x_mod_params_lora_d.ldro = modParam4;
	sx126x_mod_params_lora_d.sf   = modParam1;
	sx126x_set_lora_mod_params(0, &sx126x_mod_params_lora_d);
	sx126x_set_buffer_base_address(0, 0, 0);

	sx126x_pkt_params_lora_t sx126x_pkt_params_lora_d;
	sx126x_pkt_params_lora_d.crc_is_on 				= true;
	sx126x_pkt_params_lora_d.header_type 			= SX126X_LORA_PKT_EXPLICIT;
	sx126x_pkt_params_lora_d.invert_iq_is_on 		= false;
	sx126x_pkt_params_lora_d.pld_len_in_bytes 		= 255;
	sx126x_pkt_params_lora_d.preamble_len_in_symb 	= 8;
	sx126x_set_lora_pkt_params(0, &sx126x_pkt_params_lora_d);

	sx126x_set_dio_irq_params(0, SX126X_IRQ_ALL, (SX126X_IRQ_TX_DONE + SX126X_IRQ_TIMEOUT+ SX126X_IRQ_RX_DONE),
								 SX126X_IRQ_NONE, SX126X_IRQ_NONE);
}

void LORA_setupLoRaRX(uint32_t frequency, int32_t offset, uint8_t modParam1,
		uint8_t modParam2, uint8_t modParam3, uint8_t modParam4, uint8_t device) {

}

void LORA_Init(){
	LORA_ON();
	delay_ms(100);

	printf("SX1262 init...   ");
	sx126x_clear_irq_status(0, SX126X_IRQ_ALL);
	LORA_setupLoRaTX(868020000UL, 0, SX126X_LORA_SF8, SX126X_LORA_BW_125, SX126X_LORA_CR_4_5,
			0x02, 0x02);
	printf("SX1262 ready\n");

}

void LORA_modeLORA(){
	sx126x_clear_irq_status(0, SX126X_IRQ_ALL);
	LORA_setupLoRaTX(433000000UL, 0, SX126X_LORA_SF10, SX126X_LORA_BW_125, SX126X_LORA_CR_4_5,
				0x02, 0x02);
}

void LORA_modeFSK(){

}

uint16_t SX126X_readIrqStatus(){
	uint16_t res = 0;
	sx126x_get_irq_status(0, (sx126x_irq_mask_t*) &res );

	return res;
}

bool LORA_sendPacketLoRa(uint8_t *txbuffer, uint8_t size, uint32_t txtimeout, int8_t txpower) {

	if (size == 0) {
		return false;
	}

	sx126x_set_standby(0, SX126X_STANDBY_CFG_RC);
	sx126x_set_buffer_base_address(0, 0, 0);
	SX126X_checkBusy();

	sx126x_write_buffer(0, 0, txbuffer,	size);

	SX126X_checkBusy();

	sx126x_pkt_params_lora_t sx126x_pkt_params_lora_d;
	sx126x_pkt_params_lora_d.crc_is_on 				= true;
	sx126x_pkt_params_lora_d.header_type 			= SX126X_LORA_PKT_EXPLICIT;
	sx126x_pkt_params_lora_d.invert_iq_is_on 		= false;
	sx126x_pkt_params_lora_d.pld_len_in_bytes 		= size;
	sx126x_pkt_params_lora_d.preamble_len_in_symb 	= 8;
	sx126x_set_lora_pkt_params(0, &sx126x_pkt_params_lora_d);

	sx126x_set_tx_params(0, txpower, SX126X_RAMP_10_US);
	sx126x_set_tx(0, txtimeout);	//this starts the TX

	volatile uint16_t timeout = 10000;
	while ((!(SX126X_readIrqStatus() & SX126X_IRQ_TX_DONE)) && timeout){	//Wait for TX done
		delay_ms(1);
		timeout--;
	}

	if (SX126X_readIrqStatus() & SX126X_IRQ_TIMEOUT) {        //check for timeout
		return false;
	} else {
		return true;
	}
}

uint16_t lora_crc(uint8_t * data, uint16_t length){
	return 0;
}
/*
void LORA_Send_Bin_Packet(system_t * system, RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss){
	LORA_modeLORA();

	lora_bin_packet_t lora_bin_packet_d;
	lora_bin_packet_d.id           = 0xABCD;
	lora_bin_packet_d.packet_no    = packet_counter++;
	lora_bin_packet_d.packet_id    = 0x0001;	//paczket_id - 0x0001 -> first type of test frame
	lora_bin_packet_d.timestamp_ms = time->timestamp_ms;

	lora_bin_packet_d.vbat_10  = system->vbat_1000 / 100;	// 1mV/LSB -> 100mV/LSB
	lora_bin_packet_d.accX_100 = (int16_t)(0 * 100.0f);
	lora_bin_packet_d.accY_100 = (int16_t)(0 * 100.0f);
	lora_bin_packet_d.accZ_100 = (int16_t)(0 * 100.0f);

	lora_bin_packet_d.gyroX_10 = (int16_t)(0 * 100.0f);
	lora_bin_packet_d.gyroY_10 = (int16_t)(0 * 100.0f);
	lora_bin_packet_d.gyroZ_10 = (int16_t)(0 * 100.0f);

	lora_bin_packet_d.pressure = lps->pressure;
	lora_bin_packet_d.temp_100 = (int16_t)(lps->temp*100.0f);

	lora_bin_packet_d.lat      = gnss->lat_raw;
	lora_bin_packet_d.lon      = gnss->lon_raw;
	lora_bin_packet_d.alti_gps = gnss->alt_raw;
	lora_bin_packet_d.speed    = gnss->speed_raw;
	lora_bin_packet_d.sats     = gnss->sats_raw;
	lora_bin_packet_d.fix      = gnss->fix;

	lora_bin_packet_d.crc = lora_crc(lora_bin_packet_d.data, 49);	// <<---------------- sprawdzić czy 49 to dobra dlugosc


	if (LORA_sendPacketLoRa(lora_bin_packet_d.data, 64, 10000, LORA_TX_POWER))
		printf("LORA send OK\n");
	else
		printf("LORA send error\n");
}

void LORA_Send_BinMin_Packet(system_t * system, RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss){
	LORA_modeLORA();

	lora_binmin_packet_t lora_binmin_packet_d;
	lora_binmin_packet_d.id         = 0xABCD;
	lora_binmin_packet_d.packet_id  = 0x0002;	//paczket_id - 0x0002 -> min position frame
	lora_binmin_packet_d.vbat_10  	= system->vbat_1000 / 100;	// 1mV/LSB -> 100mV/LSB
	lora_binmin_packet_d.altitude 	= lps->altitude;
	lora_binmin_packet_d.lat      	= gnss->lat_raw;
	lora_binmin_packet_d.lon      	= gnss->lon_raw;

	if (LORA_sendPacketLoRa(lora_binmin_packet_d.data, 16, 10000, LORA_TX_POWER))
		printf("LORA send OK\n");
	else
		printf("LORA send error\n");
}

void LORA_Send_FSK_Packet(RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss){
	LORA_modeFSK();
}
*/

void LORA_Send_TMHB_Packet(uint8_t * buf){

}
//------------------- Receiver -----------------------------------------
static RF_stateMachine_t RF_stateMachine_d = RF_IDLE;
uint8_t LORA_receive(){	//uint8_t * data, uint8_t length
	uint16_t irq_status = 0;
	uint8_t buffer[128];
	sx126x_rx_buffer_status_t sx126x_rx_buffer_status_d;

	switch(RF_stateMachine_d){
		case RF_IDLE:
			RF_stateMachine_d = RF_START_RX;
			break;

		case RF_START_RX:
			sx126x_clear_irq_status(0, SX126X_IRQ_ALL);
			sx126x_set_rx(0, 800);
			RF_stateMachine_d = RF_RX_IN_PROGRESS;
			break;

		case RF_RX_IN_PROGRESS:
			irq_status = SX126X_readIrqStatus();
			if(irq_status & SX126X_IRQ_TIMEOUT)
				RF_stateMachine_d = RF_RX_TIMEOUT;
			if(!(irq_status & SX126X_IRQ_TIMEOUT) && (irq_status & SX126X_IRQ_RX_DONE))
				RF_stateMachine_d = RF_RX_DONE;
			break;

		case RF_RX_TIMEOUT:
			RF_stateMachine_d = RF_TX_START;
			break;

		case RF_RX_DONE:
			sx126x_get_rx_buffer_status(0, &sx126x_rx_buffer_status_d);
			sx126x_read_buffer(0, sx126x_rx_buffer_status_d.buffer_start_pointer, buffer, sx126x_rx_buffer_status_d.pld_len_in_bytes);
			TC_parser(buffer, sx126x_rx_buffer_status_d.pld_len_in_bytes);
			RF_stateMachine_d = RF_TX_START;
			break;

		case RF_TX_START:
			TM_HeartBeat(buffer);	//jakoś to oagrnąć lepiej/ładniej
			LORA_Send_TMHB_Packet(buffer);
			LORA_sendPacketLoRa(buffer, sizeof(TM_hearbeat_t), 1000, LORA_TX_POWER);
			RF_stateMachine_d = RF_IDLE;
			break;

		case RF_TX_IN_PROGRESS:	//dodać timeout
			irq_status = SX126X_readIrqStatus();
			if(irq_status & SX126X_IRQ_TX_DONE)
				RF_stateMachine_d = RF_IDLE;
			break;

		default:
			break;
	}

	return 1;
}

