#ifndef __ANALOG_H_
#define __ANALOG_H_

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"

#include "global.h"


#define ADC_CH_SUPPLY	1 	
#define ADC_CH_BATTERY	2
#define ADC_CH_CURRENT	3
#define ADC_CH_PRESSURE	4

#define ADC_REF		3.3

#define ADC_MULT_FACTOR_SUPPLY_VOLTS	10

#define ADC_MULT_FACTOR_BATTERY_VOLTS	10

#define ADC_MULT_FACTOR_VOLTS		0.003222


#define ADC_MULT_FACTOR_CURRENT		10
#define ADC_MULT_FACTOR_PRESSURE	10

#define PRESSURE_SENSOR_SENSITIVITY_mV_V	.020
#define PRESSURE_SENSOR_MAX_VALUE		20.0

#define CURRENT_SENSOR_CONVERSION_FACTOR	10
#define PRESSURE_SENSOR_CONVERSION_FACTOR_BAR	4000

typedef struct {
	F32 fSupplyVolts;
	F32 fBatteryVolts;
	F32 fCurrent;
	F32 fCurrentIntVolts;
	F32 fPressure;
	F32 fPressureIntVolts;
}ANALOG;

extern ANALOG analog;

//get ADC value for the passed channel
unsigned long getADCValue(unsigned char ucChannel);

//get all input analog parameters
void getOnSupplyVolts(void);

//get pressure value
void getPressureValue();

//get current value
void getCurrentValue();

#endif