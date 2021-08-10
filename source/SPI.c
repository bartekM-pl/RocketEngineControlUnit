/*
 * SPI.c
 *
 *  Created on: 20 lis 2020
 *      Author: bartek
 */
#include "MKL27Z4.h"
#include "fsl_gpio.h"
#include "fsl_port.h"
#include "fsl_spi.h"
#include "SPI.h"
/*******************************************************************************
 * Variables
 ******************************************************************************/
static spi_transfer_t masterXfer;


///*******************************************************************************
// * Code
// ******************************************************************************/
void SPI_Master_RW(uint8_t * tx, uint8_t * rx, uint8_t length){

	masterXfer.txData = tx;
	masterXfer.rxData = rx;
	masterXfer.dataSize = length;
	SPI_MasterTransferBlocking(SPI0, &masterXfer);
}
