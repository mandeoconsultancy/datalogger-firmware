#ifndef __MCP3422_h_
#define __MCP3422_h_



#include "global.h"
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"


#define MCP3422_ADD  0xD0

#define MCP3422_VREF  2.048

#define MCP3422_CHANNEL_PRESSURE_SENSOR 	0
#define MCP3422_CHANNEL_CURRENT_SENSOR 		1

#define MCP3422_BITS_CURRENT_SENSOR_12_BIT 		0
#define MCP3422_BITS_CURRENT_SENSOR_14_BIT 		1
#define MCP3422_BITS_CURRENT_SENSOR_16_BIT 		2
#define MCP3422_BITS_CURRENT_SENSOR_18_BIT 		3

#define MCP3422_GAIN_1 			0
#define MCP3422_GAIN_2 			1
#define MCP3422_GAIN_4 			2
#define MCP3422_GAIN_8 			3

#define MCP3422_EXCITATION_VOLTS	3.3

#define MCP3422_NO_OF_SAMPLES		1


F32 getVoltageFromMCP3422(UINT8 ucChannel,UINT8 ucNoOfBits,UINT8 ucGain, UINT8 ucNoOfSamples);
UINT8 writeToMCP3422( UINT8 ucDeviceAddress,UINT8 ucLocAddress,UINT8 ucData);
UINT8 readFromMCP3422(UINT8 ucDeviceAddress,UINT8* ucReadData);

#endif