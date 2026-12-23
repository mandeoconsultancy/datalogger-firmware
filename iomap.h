 #ifndef _IOMAP_H
#define _IOMAP_H

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"

#define LED_STATUS P8.6
#define LED_ON		1
#define LED_OFF		0




#define ANALOG_POWER		P2.6
#define ANALOG_POWER_ON		1
#define ANALOG_POWER_OFF	0

#define BOOSTER_POWER		P1.0
#define BOOSTER_POWER_ON	1
#define BOOSTER_POWER_OFF	0

#define ANALOG_BAT_SENSE	P2.6
#define ANALOG_BAT_SENSE_ON	1
#define ANALOG_BAT_SENSE_OFF	0


#define BLUETOOTH_POWER		P3.1
#define BLUETOOTH_POWER_ON	1
#define BLUETOOTH_POWER_OFF	0

#define RS485_POWER		P14.0
#define RS485_POWER_ON		1
#define RS485_POWER_OFF		0

#define RS485DE_PIN_STATUS	P14.5
#define RS485RE_PIN_STATUS	P0.0
#define RS485RE_ENABLE 		0
#define RS485RE_DISABLE 	1
#define RS485DE_ENABLE 		1
#define RS485DE_DISABLE 	0

#define REED_SW_STATUS		P7.4
#define REED_SW_STATUS_ACTIVE	0
#define REED_SW_STATUS_OFF	1


#define EEPROM_POWER_STATUS	P7.7
#define EEPROM_POWER_STATUS_ON	1
#define EEPROM_POWER_STATUS_OFF	0


#define MODEM_PWR 		P7.1
#define MODEM_PWR_ENABLE	1
#define MODEM_PWR_DISABLE	0

#define MODEM_PWR_KEY		P1.5
#define MODEM_DRT		P1.6


#endif