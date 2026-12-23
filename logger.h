#ifndef _LOGGER_H
#define _LOGGER_H

#include "global.h"
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"

#define LOGGER_STATUS_SLEEP 		0
#define LOGGER_STATUS_CHECK_TIME 	1
#define LOGGER_STATUS_ACQ_DATA	 	2
#define LOGGER_STATUS_TRANSMIT 		3
#define LOGGER_STATUS_POWER_DOWN	4
#define LOGGER_STATUS_POWER_UP_FULL	5
#define LOGGER_STATUS_FULL_OPERATION	6
#define LOGGER_STATUS_BT_WAIT		7

#define LOGGER_BT_WAIT_TIMEOUT_SEC	60
#define LOGGER_MAX_AWAKE_SEC		300U   /* 5 min hard cap: force POWER_DOWN if any active state runs this long */

#define LOGGER_SLEEP_60_SEC	15				
#define LOGGER_SLEEP_12_SEC	4		

#define LOGGER_SLEEP_DURATION_MAX LOGGER_SLEEP_12_SEC


typedef struct
{
	UINT16 uiSleepTimerSeconds;
	UINT16 uiScanTimerSeconds;
	UINT16 uiLogTimerSeconds;
	UINT16 uiTransmitTimerMinutes;
	
	
	UINT32 ulPulseCounter;
	
	
	UINT8 ucFlagPowerStatus;
	UINT8 ucFlagPowerONModem;
	UINT8 ucFlagPowerONBluetooth;
	UINT8 ucFlagPowerONAnalog;
	UINT8 ucFlagPowerONRS485;
	UINT8 ucFlagRTCInterrupt;
	UINT8 ucFlagAcqdataFlag;
	
	UINT8 ucFlagPowerUpSendData;
	UINT8 ucFlagConfigDownload;
	
	UINT8 ucDataTransmitMaxdDurationMin;
	UINT8 ucDataTransmitMaxdDurationMinExtWakeup;

	UINT8 ucFlagSendSMSAlert;
	UINT8 ucFlagXmitNow;
	UINT8 ucModemRestarted;
	UINT8 ucFlagRTCSynced;

	UINT8 ucSMSAlarmIndex;
	UINT8 ucSMSSimulated;
	UINT8 ucSMSAlarmSuffix;  /* 0=initial alert, 1=continues, 2=cleared */
	F32   fSMSAlarmValue;

	UINT8 ucFlagDownloadCert; /* set by CERT_FTP_DOWNLOAD BT cmd; cleared after download */

}SYSTEM;
extern SYSTEM system;




void scanData(void);

void saveChannelDataToFlash(void);



void transmitData(void);
UINT8 readDataToBeTransmittedFromEeprom(UINT32 ulStartPacket, UINT32 ulNoOfPackets);
void checkIfItsTimeForDataTransmission(void);
void checkBufferForCommands(UINT8* pucBuffer, UINT16 uiBufferSize, UINT8 ucClearBuffer);

#endif 