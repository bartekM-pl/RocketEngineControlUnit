/*
 * igniter.c
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "fsl_gpio.h"
#include "analog.h"
#include "igniter.h"

uint8_t IGN_check(){
	if(Analog_getIGN() < 2.0f) return 1;
	else return 0;
}
