#include "memory.h"
#include "eeprom.h"
#include "generalFunctions.h"
#include "uart.h"
#include "logger.h"
#include "modem.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_serial.h"


FLAGS_UNITS 	flagsUnit;
MODEM_SETUP_SETTINGS 	modemSetupSettings;
SERVER_HPPT 	serverHttp;
METER 		meter;
SERVER_UDP 	serverUdp;
SERVER_FPT 	serverFtp;
SERVER_MQTT 	serverMqtt;
CHANNEL_CONFIG 	channelConfig[CHANNEL_CONFIG_MAX];
ALARM_CONFIG 	alarmConfig[ALARM_CONFIG_MAX];
MOBUS_CONFIG 	modbusConfig[MODBUS_CONFIG_MAX];
DATA_STORAGE 	dataStorage;
CERT_FTP_CONFIG	certFtpConfig;
UINT8 ucAlertMobileNumber2[15];
UINT8 ucAlertMobileNumber3[15];

UINT8 readStoredConfigs(void)
{
	UINT8 ucCntr=0;
	readExtEEPROMArray(MEMORY_LOC_FLAGS_UNIT,flagsUnit.ucArray,MEMORY_LOC_FLAGS_UNIT_SIZE);
	debugSendStr((UINT8C*)"\r\n\r\n\r\n 2Channellogger");
	debugSendStr((UINT8C*)"\r\nVersion 1.0.0-------------------");
	
	debugSendStr((UINT8C*)"\r\nFlags , Reg : ");debugSendLong(flagsUnit.PARA.ucStatusRegistration,2);
	debugSendStr((UINT8C*)", Server : ");debugSendLong(flagsUnit.PARA.ucStatusServerConfig,2);
	debugSendStr((UINT8C*)", Meter : ");debugSendLong(flagsUnit.PARA.ucStatusMeterConfig,2);
	debugSendStr((UINT8C*)", Channel : ");debugSendLong(flagsUnit.PARA.ucStatusChannelConfig,2);
	debugSendStr((UINT8C*)", Alarm : ");debugSendLong(flagsUnit.PARA.ucStatusAlarmConfig,2);
	debugSendStr((UINT8C*)", Modbus : ");debugSendLong(flagsUnit.PARA.ucModbusConfigStatus,2);
	
	if(flagsUnit.PARA.ucEepromStatus!='Y')
	{
			
		debugSendStr((UINT8C*)"\r\nResetting EEPROM");
		
		//flags
		flagsUnit.PARA.ucStatusRegistration	= 0;
		flagsUnit.PARA.ucStatusServerConfig	= 0;
		flagsUnit.PARA.ucStatusMeterConfig	= 0;
		flagsUnit.PARA.ucStatusChannelConfig	= 0;
		flagsUnit.PARA.ucStatusAlarmConfig	= 0;
		flagsUnit.PARA.ucModbusConfigStatus	= 0;
		flagsUnit.PARA.ucInstallationState	= INSTALLATION_STATE_NOT_INSTALLED;
		writeExtEEPROMArray(MEMORY_LOC_FLAGS_UNIT,flagsUnit.ucArray,MEMORY_LOC_FLAGS_UNIT_SIZE);

		//METER
		meter.PARA.ulMeterId			=0;
		meter.PARA.uiScanningInterwalSec	=30;
		meter.PARA.uiLoggingInterwalSec		=900;
		meter.PARA.fPipeDia			=0.121;
		meter.PARA.ucDataTransferMode		=1;
		meter.PARA.ucNoOfChannels		=0;
		meter.PARA.ucNoOfAlarms			=0;
		meter.PARA.ucNoOfModbus			=0;
		meter.PARA.fUTCOffsetSec		=19800;
		meter.PARA.ucUseTLS			=0;

		//writeToI2CEeprom(MEMORY_LOC_METER,meter.ucArray,6);ucaAcqTime
		copyString(meter.PARA.ucaAcqTime,MEMORY_LOC_METER_ACQ_TIME_LENGTH,(UINT8*)"00052355");
		copyString(meter.PARA.ucMeterSlno,MEMORY_LOC_METER_SLNO_LENGTH,(UINT8*)"SLNO0000000000");
		copyString(meter.PARA.ucMeterKey,MEMORY_LOC_METER_KEY_LENGTH,(UINT8*)"KEY0000000000");
		copyString(meter.PARA.ucLocationLatitude,MEMORY_LOC_METER_LOC_LAT_LENGTH,(UINT8*)"13.041675855370386");
		copyString(meter.PARA.ucLocationLongitude,MEMORY_LOC_METER_LOC_LONG_LENGTH,(UINT8*)"77.54622690606723");
		copyString(meter.PARA.ucDeviceMobileNumber,MEMORY_LOC_METER_DEV_MOBILE_NO_LENGTH,(UINT8*)"-");
		copyString(meter.PARA.ucAlertMobileNumber,MEMORY_LOC_METER_ALERT_MOBILE_NO_LENGTH,(UINT8*)"-");
		meter.PARA.ucTxScheduleMode = TX_SCHEDULE_MODE_FREQ;
		copyString(meter.PARA.ucTxFreqMinStr,MEMORY_LOC_TX_FREQ_MIN_STR_LENGTH,(UINT8*)"1440");
		copyString(meter.PARA.ucDataTransferInt1,MEMORY_LOC_METER_DATA_TRANSFER_TIME_1_LENGTH,(UINT8*)"0300");
		copyString(meter.PARA.ucDataTransferInt2,MEMORY_LOC_METER_DATA_TRANSFER_TIME_2_LENGTH,(UINT8*)"0600");
		copyString(meter.PARA.ucDataTransferInt3,MEMORY_LOC_METER_DATA_TRANSFER_TIME_3_LENGTH,(UINT8*)"0900");
		copyString(meter.PARA.ucDataTransferInt4,MEMORY_LOC_METER_DATA_TRANSFER_TIME_4_LENGTH,(UINT8*)"1800");
		copyString(meter.PARA.ucDataTransferInt5,MEMORY_LOC_METER_DATA_TRANSFER_TIME_5_LENGTH,(UINT8*)"2300");
		meter.PARA.ucMaxTranmissionInverwal = 5;
		meter.PARA.ucTransmitPacketsPerTransmission = 5;

		writeExtEEPROMArray(MEMORY_LOC_METER,meter.ucArray,MEMORY_LOC_METER_SIZE);

		
		//APN
		copyString(modemSetupSettings.PARA.ucModemSetupSettingsPre,MEMORY_LOC_APN_SETTINGS_PRE_SIZE,(UINT8*)"");
		copyString(modemSetupSettings.PARA.ucModemSetupSettingsPost,MEMORY_LOC_APN_SETTINGS_POST_SIZE,(UINT8*)"AT+QICSGP=1,1,\"airtelgprs.com\",\"\",\"\"\r\n");
		writeExtEEPROMArray(MEMORY_LOC_MODEM_SETUP_COMMAND,modemSetupSettings.ucArray,MEMORY_LOC_MODEM_SETUP_COMMAND_SIZE);
		
		//old -216.48.176.81
		//new -13.233.239.119
		
		//SERVER HTTP
		copyString(serverHttp.PARA.ucSerAdd,MEMORY_LOC_HTTP_SERVER_SERVER_ADD_SIZE,(UINT8*)"13.233.239.119");
		copyString(serverHttp.PARA.ucSerPath,MEMORY_LOC_HTTP_SERVER_SERVER_PATH_SIZE,(UINT8*)"/API/");
		copyString(serverHttp.PARA.ucSerAppName,MEMORY_LOC_HTTP_SERVER_SERVER_APP_SIZE,(UINT8*)"");
		copyString(serverHttp.PARA.ucSerPort,MEMORY_LOC_HTTP_SERVER_SERVER_PORT_SIZE,(UINT8*)"2030");
		writeExtEEPROMArray(MEMORY_LOC_HTTP_SERVER,serverHttp.ucArray,MEMORY_LOC_HTTP_SERVER_SIZE);
		
		//SERVER UDP
		copyString(serverUdp.PARA.ucSerAdd,MEMORY_LOC_UDP_SERVER_ADDRESS_SIZE,(UINT8*)"");
		copyString(serverUdp.PARA.ucSerPort,MEMORY_LOC_UDP_SERVER_PORT_SIZE,(UINT8*)"");
		writeExtEEPROMArray(MEMORY_LOC_UDP_SERVER,serverUdp.ucArray,MEMORY_LOC_UDP_SERVER_SIZE);

		//SERVER FTP
		copyString(serverFtp.PARA.ucSerAdd,MEMORY_LOC_FTP_SERVER_ADD_SIZE,(UINT8*)"");
		copyString(serverFtp.PARA.ucSerUserName,MEMORY_LOC_FTP_SERVER_USERNAME_SIZE,(UINT8*)"");
		copyString(serverFtp.PARA.ucSerPassword,MEMORY_LOC_FTP_SERVER_PASSWORD_SIZE,(UINT8*)"");
		copyString(serverFtp.PARA.ucSerFilePath,MEMORY_LOC_FTP_SERVER_FILE_PATH_SIZE,(UINT8*)"");
		copyString(serverFtp.PARA.ucSerPort,MEMORY_LOC_FTP_SERVER_PORT_SIZE,(UINT8*)"");
		writeExtEEPROMArray(MEMORY_LOC_FTP_SERVER,serverFtp.ucArray,MEMORY_LOC_FTP_SERVER_SIZE);

		//MQTT
		copyString(serverMqtt.PARA.ucSerAdd,MEMORY_LOC_MQTT_SERVER_ADDRESS_SIZE,(UINT8*)"");
		copyString(serverMqtt.PARA.ucSerUsername,MEMORY_LOC_MQTT_SERVER_USERNAME_SIZE,(UINT8*)"");
		copyString(serverMqtt.PARA.ucSerPassword,MEMORY_LOC_MQTT_SERVER_PASSWORD_SIZE,(UINT8*)"");
		copyString(serverMqtt.PARA.ucTopicPublish,MEMORY_LOC_MQTT_SERVER_TOPIC_PUB_SIZE,(UINT8*)"");
		copyString(serverMqtt.PARA.ucTopicSubscribe,MEMORY_LOC_MQTT_SERVER_TOPIC_SUB_SIZE,(UINT8*)"");
		copyString(serverMqtt.PARA.ucSerPort,MEMORY_LOC_MQTT_SERVER_PORT_SIZE,(UINT8*)"");
		writeExtEEPROMArray(MEMORY_LOC_MQTT_SERVER,serverMqtt.ucArray,MEMORY_LOC_MQTT_SERVER_SIZE);
		
		//store config default value
		dataStorage.PARA.ulPacketCounterWrite=0;
		dataStorage.PARA.ulPacketCounterSend=0;
		writeExtEEPROMArray(MEMORY_LOC_DATA_STORAGE,dataStorage.ucArray,MEMORY_LOC_DATA_STORAGE_SIZE);
		
		
		//INDIVIDUAL VARIABLES
		system.ulPulseCounter=0;
		writeExtEEPROMLong(MEMORY_LOC_PULSE_CNTR,system.ulPulseCounter);
		
		
		//fresh eeprom
		flagsUnit.PARA.ucEepromStatus='Y';
		flagsUnit.PARA.ucStatusRegistration	= 0;
		flagsUnit.PARA.ucStatusServerConfig	= 0;
		flagsUnit.PARA.ucStatusMeterConfig	= 0;
		flagsUnit.PARA.ucStatusChannelConfig	= 0;
		flagsUnit.PARA.ucStatusAlarmConfig	= 0;
		flagsUnit.PARA.ucModbusConfigStatus	= 0;
		writeExtEEPROMArray(MEMORY_LOC_FLAGS_UNIT,flagsUnit.ucArray,MEMORY_LOC_FLAGS_UNIT_SIZE);
		
	}
	
	
 	
		
	
	readExtEEPROMArray(MEMORY_LOC_FLAGS_UNIT,flagsUnit.ucArray,MEMORY_LOC_FLAGS_UNIT_SIZE);
	readExtEEPROMArray(MEMORY_LOC_METER,meter.ucArray,MEMORY_LOC_METER_SIZE);
	
	if(meter.PARA.fUTCOffsetSec==0)
		meter.PARA.fUTCOffsetSec=19800;

	if(meter.PARA.ucTransmitPacketsPerTransmission>5)
		meter.PARA.ucTransmitPacketsPerTransmission=5;

	if(meter.PARA.ucTxScheduleMode != TX_SCHEDULE_MODE_FREQ &&
	   meter.PARA.ucTxScheduleMode != TX_SCHEDULE_MODE_TOD)
		meter.PARA.ucTxScheduleMode = TX_SCHEDULE_MODE_FREQ;
	if(meter.PARA.ucTxFreqMinStr[0] < '0' || meter.PARA.ucTxFreqMinStr[0] > '9')
		copyString(meter.PARA.ucTxFreqMinStr, MEMORY_LOC_TX_FREQ_MIN_STR_LENGTH, (UINT8*)"1440");
	
	debugSendStr((UINT8C*)"\r\nMeter Settings \r\nMeterID   : ");debugSendLong(meter.PARA.ulMeterId,5);
	debugSendStr((UINT8C*)"\r\nSlno : ");debugSendStr(meter.PARA.ucMeterSlno);
	debugSendStr((UINT8C*)"\r\nKey : ");debugSendStr(meter.PARA.ucMeterKey);
	debugSendStr((UINT8C*)"\r\nScan Sec  : ");debugSendLong(meter.PARA.uiScanningInterwalSec,5);
	debugSendStr((UINT8C*)"\r\nLog  Sec  : ");debugSendLong(meter.PARA.uiLoggingInterwalSec,5);
	debugSendStr((UINT8C*)"\r\nTra mode  : ");debugSendLong(meter.PARA.ucDataTransferMode,5);
	debugSendStr((UINT8C*)"\r\nChannels  : ");debugSendLong(meter.PARA.ucNoOfChannels,5);
	debugSendStr((UINT8C*)"\r\nAlarms    : ");debugSendLong(meter.PARA.ucNoOfAlarms,5);
	debugSendStr((UINT8C*)"\r\nModbus    : ");debugSendLong(meter.PARA.ucNoOfModbus,5);
	debugSendStr((UINT8C*)"\r\nUTCOFFset : ");debugSendFloatAuto(meter.PARA.fUTCOffsetSec);
	debugSendStr((UINT8C*)"\r\nPkts/trans: ");debugSendLong(meter.PARA.ucTransmitPacketsPerTransmission,5);
	debugSendStr((UINT8C*)"\r\nTxSched   : ");debugSendLong(meter.PARA.ucTxScheduleMode,2);
	debugSendStr((UINT8C*)"\r\nTxFreqMin : ");debugSendStr(meter.PARA.ucTxFreqMinStr);
	debugSendStr((UINT8C*)"\r\nTOD1      : ");debugSendStr(meter.PARA.ucDataTransferInt1);
	debugSendStr((UINT8C*)"\r\nTOD2      : ");debugSendStr(meter.PARA.ucDataTransferInt2);
	debugSendStr((UINT8C*)"\r\nTOD3      : ");debugSendStr(meter.PARA.ucDataTransferInt3);
	debugSendStr((UINT8C*)"\r\nTOD4      : ");debugSendStr(meter.PARA.ucDataTransferInt4);
	debugSendStr((UINT8C*)"\r\nTOD5      : ");debugSendStr(meter.PARA.ucDataTransferInt5);
	
	readExtEEPROMArray(MEMORY_LOC_MODEM_SETUP_COMMAND,modemSetupSettings.ucArray,MEMORY_LOC_MODEM_SETUP_COMMAND_SIZE);
	debugSendStr((UINT8C*)"\r\n       MODEM Cmd \r\nPre : ");debugSendStr(modemSetupSettings.PARA.ucModemSetupSettingsPre);	
	debugSendStr((UINT8C*)"\r\nPost : ");debugSendStr(modemSetupSettings.PARA.ucModemSetupSettingsPost);	

	
	
	readExtEEPROMArray(MEMORY_LOC_HTTP_SERVER,serverHttp.ucArray,MEMORY_LOC_HTTP_SERVER_SIZE);
	debugSendStr((UINT8C*)"\r\n       HTTP Settings\r\nADD : ");debugSendStr(serverHttp.PARA.ucSerAdd);	
	debugSendStr((UINT8C*)"\r\nPort : ");debugSendStr(serverHttp.PARA.ucSerPort);	
	debugSendStr((UINT8C*)"\r\nApp : ");debugSendStr(serverHttp.PARA.ucSerAppName);
	debugSendStr((UINT8C*)"\r\nPath : ");debugSendStr(serverHttp.PARA.ucSerPath);
	
	
	readExtEEPROMArray(MEMORY_LOC_UDP_SERVER,serverUdp.ucArray,MEMORY_LOC_UDP_SERVER_SIZE);
	debugSendStr((UINT8C*)"\r\n       UDP Settings\r\nADD : ");debugSendStr(serverUdp.PARA.ucSerAdd);	
	debugSendStr((UINT8C*)"\r\nPort : ");debugSendStr(serverUdp.PARA.ucSerPort);	
	
	
	readExtEEPROMArray(MEMORY_LOC_FTP_SERVER,serverFtp.ucArray,MEMORY_LOC_FTP_SERVER_SIZE);
//	debugSendStr((UINT8C*)"\r\n       FTP Settings\r\nADD : ");debugSendStr(serverFtp.PARA.ucSerAdd);
//	debugSendStr((UINT8C*)"\r\nUSN : ");debugSendStr(serverFtp.PARA.ucSerUserName);	
//	debugSendStr((UINT8C*)"\r\nPWD : ");debugSendStr(serverFtp.PARA.ucSerPassword);	
//	debugSendStr((UINT8C*)"\r\nPath: ");debugSendStr(serverFtp.PARA.ucSerFilePath);
	
	readExtEEPROMArray(MEMORY_LOC_MQTT_SERVER,serverMqtt.ucArray,MEMORY_LOC_MQTT_SERVER_SIZE);
//	debugSendStr((UINT8C*)"\r\n       MQTT Settings\r\nADD : ");debugSendStr(serverMqtt.PARA.ucSerAdd);	
//	debugSendStr((UINT8C*)"\r\nUSN : ");debugSendStr(serverMqtt.PARA.ucSerUsername);	
//	debugSendStr((UINT8C*)"\r\nPWD : ");debugSendStr(serverMqtt.PARA.ucSerPassword);
//	debugSendStr((UINT8C*)"\r\nPub : ");debugSendStr(serverMqtt.PARA.ucTopicPublish);
//	debugSendStr((UINT8C*)"\r\nSub : ");debugSendStr(serverMqtt.PARA.ucTopicSubscribe);
//	debugSendStr((UINT8C*)"\r\nPort : ");debugSendStr(serverMqtt.PARA.ucSerPort);
	
	readExtEEPROMArray(MEMORY_LOC_DATA_STORAGE,dataStorage.ucArray,MEMORY_LOC_DATA_STORAGE_SIZE);
	dataStorage.PARA.ulSizeOfIndividualPacket=SIZE_DATA_STORAGE_DATE_BYTES+(SIZE_DATA_STORAGE_IND_CHANNEL*meter.PARA.ucNoOfChannels)+1;//+1 # is used to indicate start of packet
	dataStorage.PARA.ulMaxNoOfPacketsAllowed= (MEMORY_LOC_DATA_STORAGE_END_LOCATON - MEMORY_LOC_DATA_STORAGE_START) / dataStorage.PARA.ulSizeOfIndividualPacket;
	
	readExtEEPROMChar(MEMORY_LOC_DATA_STORAGE_FLASH_WRAPPED, &dataStorage.PARA.ucFlashWrapped);

	if( (dataStorage.PARA.ulPacketCounterWrite>100000) || ((dataStorage.PARA.ulPacketCounterSend>100000)) )
	{
		dataStorage.PARA.ulPacketCounterWrite=0;
		dataStorage.PARA.ulPacketCounterSend=0;
		dataStorage.PARA.ucFlashWrapped=0;
		writeExtEEPROMChar(MEMORY_LOC_DATA_STORAGE_FLASH_WRAPPED, dataStorage.PARA.ucFlashWrapped);
	}
	
	debugSendStr((UINT8C*)"\r\n       DataStorage\r\nWrite ADD : ");debugSendLong(dataStorage.PARA.ulPacketCounterWrite,5);	
	debugSendStr((UINT8C*)"\r\nSent Add : ");debugSendLong(dataStorage.PARA.ulPacketCounterSend,5);	
	debugSendStr((UINT8C*)"\r\nPkt Size : ");debugSendLong(dataStorage.PARA.ulSizeOfIndividualPacket,5);	
	debugSendStr((UINT8C*)"\r\nPkt Max : ");debugSendLong(dataStorage.PARA.ulMaxNoOfPacketsAllowed,5);	
	
	
	readExtEEPROMLong(MEMORY_LOC_PULSE_CNTR,&system.ulPulseCounter);
	debugSendStr((UINT8C*)"\r\n	Individual variables \r\n PulseCntr: ");debugSendLong(system.ulPulseCounter,8);

	readExtEEPROMArray(MEMORY_LOC_CERT_FTP_CONFIG,certFtpConfig.ucArray,MEMORY_LOC_CERT_FTP_CONFIG_SIZE);
	readExtEEPROMArray(MEMORY_LOC_ALERT_MOBILE_NO_2,ucAlertMobileNumber2,MEMORY_LOC_ALERT_MOBILE_NO_2_LEN);
	readExtEEPROMArray(MEMORY_LOC_ALERT_MOBILE_NO_3,ucAlertMobileNumber3,MEMORY_LOC_ALERT_MOBILE_NO_3_LEN);

	/* Load saved IMEI from EEPROM. fetchAndSaveIMEI() (called from main) will
	   query the modem and write this location if it does not yet hold valid data. */
	readExtEEPROMArray(MEMORY_LOC_IMEI, modem.ucIMEINumber, MEMORY_LOC_IMEI_SIZE);
	modem.ucIMEINumber[15] = 0x00;
	debugSendStr((UINT8C*)"\r\nIMEI (EEPROM): ");
	debugSendStr(modem.ucIMEINumber);

	//read channel config
	for(ucCntr=0;ucCntr<meter.PARA.ucNoOfChannels;ucCntr++)
	{
		readExtEEPROMArray(MEMORY_LOC_CHANNEL_CONFIG+((UINT16)ucCntr*MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL),channelConfig[ucCntr].ucArray,MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL);
		debugSendStr((UINT8C*)"\r\nMeter Config: ");debugSendLong(ucCntr,1);
		debugSendStr((UINT8C*)" Type: ");debugSendStr(channelConfig[ucCntr].PARA.ucType);
		debugSendStr((UINT8C*)" Mode: ");debugSendStr(channelConfig[ucCntr].PARA.ucMode);
		
	}
	
	for(ucCntr=0;ucCntr<meter.PARA.ucNoOfAlarms;ucCntr++)
	{
		readExtEEPROMArray(MEMORY_LOC_ALARM_CONFIG+((UINT16)ucCntr*MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL),alarmConfig[ucCntr].ucArray,MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL);
		debugSendStr((UINT8C*)"\r\n\r\nAlarm Config: ");debugSendLong(ucCntr,1);
		debugSendStr((UINT8C*)" CH: ");debugSendLong(alarmConfig[ucCntr].PARA.ucChannelID,2);
	}
	for(ucCntr=0;ucCntr<meter.PARA.ucNoOfModbus;ucCntr++)
	{
		readExtEEPROMArray(MEMORY_LOC_MODBUS_CONFIG+((UINT16)ucCntr*MEMORY_LOC_MODBUS_CONFIG_SIZE_INDIVIDUAL),modbusConfig[ucCntr].ucArray,MEMORY_LOC_MODBUS_CONFIG_SIZE_INDIVIDUAL);
		debugSendStr((UINT8C*)"\r\n\r\nModbus Config: ");debugSendLong(ucCntr,1);
		debugSendStr((UINT8C*)" ID: ");debugSendLong(modbusConfig[ucCntr].PARA.ucSlaveID,2);
	}
		
	
	return SUCCESS;
}