#include "logger_internet.h"
#include "global.h"
#include "logger.h"
#include "global.h"
#include "iomap.h"
#include "delay.h"
#include "lowPower.h"
#include "analog.h"
#include "uart.h"
#include "eeprom.h"
#include "modem.h"
#include "memory.h"
#include "generalFunctions.h"
#include "lowpower.h"
#include "rtc.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"



void powerUp(void)
{
	UINT16 uiLoc;
	UINT8 ucErrorFlag=0;
	UINT8 ucModemProcessFlag=1;
	//if(modem.ucState==MODEM_STATE_POST_DATA)
	{
		modem.ucIMEINumber[15]=0x00;
		uartModem.ucTraBuffer[0]=0x00;
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"REQUEST_TYPE\":\"POWER_UP\",",GENERAL_PURPOSE_BUFF_SIZE);
		
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"IMEI\":\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,modem.ucIMEINumber,GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"}",GENERAL_PURPOSE_BUFF_SIZE);
	}
	
	gprsTranferDataToServer4G(&ucModemProcessFlag,
			METER_DATA_TRANSFER_MODE_TCP,
			serverHttp.PARA.ucSerAdd,
			serverHttp.PARA.ucSerPath,
			serverHttp.PARA.ucSerAppName,
			serverHttp.PARA.ucSerPort,
			0,
			serverMqtt.PARA.ucSerAdd,
			serverMqtt.PARA.ucSerPort,
			serverMqtt.PARA.ucSerUsername,
			serverMqtt.PARA.ucSerPassword,
			serverMqtt.PARA.ucTopicSubscribe,
			serverMqtt.PARA.ucTopicPublish,
			serverFtp.PARA.ucSerAdd,
			serverFtp.PARA.ucSerUserName,
			serverFtp.PARA.ucSerPassword,
			serverFtp.PARA.ucSerFilePath,
			serverFtp.PARA.ucSerPort,
			uartModem.ucTraBuffer);
	if(ucModemProcessFlag==0)
	{
		uartModem.ucTraBuffer[0]=0x00;
		//concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{\"STATUS\":\"SUCCESS\",\"MESSAGE\":\"\",\"METER_ID\":\"02000000\",\"METER_SLNO\":\"202307002\",\"METER_KEY\":\"RWFUAZADDYSFZNCGCJGI\",\"IMEI_NUMBER\":\"863852069471415\",\"BOARD_TYPE\":\"00000000\",\"HTTP_SERVER_ADD\":\"164.52.212.118\",\"HTTP_SERVER_PORT\":\"20230\",\"HTTP_APP\":\"2chLogHttp\",\"DATE_TIME\":\"1692351592\"}",GENERAL_PURPOSE_BUFF_SIZE);
		if(getParameterFromJsonString(uartModem.ucRecvBuffer,(UINT8*)"UTC",ucGeneralPurposeBuffer,15)==SUCCESS)
		{
			getRTCFromEpochTimeString(ucGeneralPurposeBuffer,meter.PARA.fUTCOffsetSec);
			system.ucFlagRTCSynced=1;
		}

		system.ucFlagPowerUpSendData=0;
	}
}



void imieRegisrations(void)
{
	UINT16 uiLoc;
	UINT8 ucErrorFlag=0;
	UINT8 ucModemProcessFlag=1;
	//if(modem.ucState==MODEM_STATE_POST_DATA)
	{
		modem.ucIMEINumber[15]=0x00;
		uartModem.ucTraBuffer[0]=0x00;
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"REQUEST_TYPE\":\"CONFIG_REGISTRATION\",",GENERAL_PURPOSE_BUFF_SIZE);
		
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"IMEI\":\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,modem.ucIMEINumber,GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"}",GENERAL_PURPOSE_BUFF_SIZE);
	}
	
	
	gprsTranferDataToServer4G(&ucModemProcessFlag,
			METER_DATA_TRANSFER_MODE_TCP,
			serverHttp.PARA.ucSerAdd,
			serverHttp.PARA.ucSerPath,
			serverHttp.PARA.ucSerAppName,
			serverHttp.PARA.ucSerPort,
			0,
			serverMqtt.PARA.ucSerAdd,
			serverMqtt.PARA.ucSerPort,
			serverMqtt.PARA.ucSerUsername,
			serverMqtt.PARA.ucSerPassword,
			serverMqtt.PARA.ucTopicSubscribe,
			serverMqtt.PARA.ucTopicPublish,
			serverFtp.PARA.ucSerAdd,
			serverFtp.PARA.ucSerUserName,
			serverFtp.PARA.ucSerPassword,
			serverFtp.PARA.ucSerFilePath,
			serverFtp.PARA.ucSerPort,
			uartModem.ucTraBuffer);		
	if(ucModemProcessFlag==0)
	{
		uartModem.ucTraBuffer[0]=0x00;
		//concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{\"STATUS\":\"SUCCESS\",\"MESSAGE\":\"\",\"METER_ID\":\"02000000\",\"METER_SLNO\":\"202307002\",\"METER_KEY\":\"RWFUAZADDYSFZNCGCJGI\",\"IMEI_NUMBER\":\"863852069471415\",\"BOARD_TYPE\":\"00000000\",\"HTTP_SERVER_ADD\":\"164.52.212.118\",\"HTTP_SERVER_PORT\":\"20230\",\"HTTP_APP\":\"2chLogHttp\",\"DATE_TIME\":\"1692351592\"}",GENERAL_PURPOSE_BUFF_SIZE);
		if(searchString(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,(UINT8*)"SUCCESS",7,&uiLoc)==SUCCESS)
		{
			if(getParameterFromJsonString(uartModem.ucRecvBuffer,(UINT8*)"METER_SLNO",meter.PARA.ucMeterSlno,MEMORY_LOC_METER_SLNO_LENGTH)==FAILURE)
			{
				ucErrorFlag=1;
			}
			
			//checkBufferForCommands(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,1);
			
			if(ucErrorFlag==0)
			{
				flagsUnit.PARA.ucStatusRegistration = 1;	
				writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_REGISTRATION,flagsUnit.PARA.ucStatusRegistration);
				
				//writeExtEEPROMArray(MEMORY_LOC_HTTP_SERVER,serverHttp.ucArray,MEMORY_LOC_HTTP_SERVER_SIZE);
				//writeExtEEPROMLong(MEMORY_LOC_METER_ID,meter.PARA.ulMeterId);
				
				
				writeExtEEPROMArray(MEMORY_LOC_METER,meter.ucArray,MEMORY_LOC_METER_SIZE);
			}
		}
	}	
}


void downloadServerConfig(void)
{
	UINT16 uiLoc;
	UINT8 ucErrorFlag=0;
	UINT8 ucModemProcessFlag=1;
	//if(modem.ucState==MODEM_STATE_POST_DATA)
	{
		modem.ucIMEINumber[15]=0x00;
		uartModem.ucTraBuffer[0]=0x00;
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"REQUEST_TYPE\":\"CONFIG_SERVERS\",",GENERAL_PURPOSE_BUFF_SIZE);
		
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"IMEI\":\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,modem.ucIMEINumber,GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"}",GENERAL_PURPOSE_BUFF_SIZE);
	}
	
	
	gprsTranferDataToServer4G(&ucModemProcessFlag,
			METER_DATA_TRANSFER_MODE_TCP,
			serverHttp.PARA.ucSerAdd,
			serverHttp.PARA.ucSerPath,
			serverHttp.PARA.ucSerAppName,
			serverHttp.PARA.ucSerPort,
			0,
			serverMqtt.PARA.ucSerAdd,
			serverMqtt.PARA.ucSerPort,
			serverMqtt.PARA.ucSerUsername,
			serverMqtt.PARA.ucSerPassword,
			serverMqtt.PARA.ucTopicSubscribe,
			serverMqtt.PARA.ucTopicPublish,
			serverFtp.PARA.ucSerAdd,
			serverFtp.PARA.ucSerUserName,
			serverFtp.PARA.ucSerPassword,
			serverFtp.PARA.ucSerFilePath,
			serverFtp.PARA.ucSerPort,
			uartModem.ucTraBuffer);		
	if(ucModemProcessFlag==0)
	{
		uartModem.ucTraBuffer[0]=0x00;
		//concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{\"STATUS\":\"SUCCESS\",\"MESSAGE\":\"\",\"METER_ID\":\"02000000\",\"METER_SLNO\":\"202307002\",\"METER_KEY\":\"RWFUAZADDYSFZNCGCJGI\",\"IMEI_NUMBER\":\"863852069471415\",\"BOARD_TYPE\":\"00000000\",\"HTTP_SERVER_ADD\":\"164.52.212.118\",\"HTTP_SERVER_PORT\":\"20230\",\"HTTP_APP\":\"2chLogHttp\",\"DATE_TIME\":\"1692351592\"}",GENERAL_PURPOSE_BUFF_SIZE);
		if(searchString(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,(UINT8*)"SUCCESS",7,&uiLoc)==SUCCESS)
		{
			if(getParameterFromJsonString(uartModem.ucRecvBuffer,(UINT8*)"HTTP_SERVER_ADD",serverHttp.PARA.ucSerAdd,MEMORY_LOC_HTTP_SERVER_SERVER_ADD_SIZE)==FAILURE)
			{
				ucErrorFlag=1;
			}
			//checkBufferForCommands(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,1);
			
			
			if(ucErrorFlag==0)
			{
				flagsUnit.PARA.ucStatusServerConfig = 1;	
				writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_SERVER_CONFIG,flagsUnit.PARA.ucStatusServerConfig);
				
				//writeExtEEPROMArray(MEMORY_LOC_APN_SETTINGS,apnSettings.ucArray,MEMORY_LOC_APN_SETTINGS_SIZE);
				
				//writeExtEEPROMArray(MEMORY_LOC_HTTP_SERVER,serverHttp.ucArray,MEMORY_LOC_HTTP_SERVER_SIZE);
				//writeExtEEPROMArray(MEMORY_LOC_HTTP_SERVER,serverUdp.ucArray,MEMORY_LOC_UDP_SERVER_SIZE);
				//writeExtEEPROMArray(MEMORY_LOC_FTP_SERVER,serverFtp.ucArray,MEMORY_LOC_FTP_SERVER_SIZE);
				//writeExtEEPROMArray(MEMORY_LOC_MQTT_SERVER,serverMqtt.ucArray,MEMORY_LOC_MQTT_SERVER_SIZE);
				
			}
			
			
		}
	}	
}


void downloadMeterConfig(void)
{
	UINT16 uiLoc;
	UINT8 ucErrorFlag=0;
	UINT8 ucModemProcessFlag=1;
	//if(modem.ucState==MODEM_STATE_POST_DATA)
	{
		modem.ucIMEINumber[15]=0x00;
		uartModem.ucTraBuffer[0]=0x00;
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"REQUEST_TYPE\":\"CONFIG_METER\",",GENERAL_PURPOSE_BUFF_SIZE);
		
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"IMEI\":\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,modem.ucIMEINumber,GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"}",GENERAL_PURPOSE_BUFF_SIZE);
	}
	
	
	gprsTranferDataToServer4G(&ucModemProcessFlag,
			METER_DATA_TRANSFER_MODE_TCP,
			serverHttp.PARA.ucSerAdd,
			serverHttp.PARA.ucSerPath,
			serverHttp.PARA.ucSerAppName,
			serverHttp.PARA.ucSerPort,
			0,
			serverMqtt.PARA.ucSerAdd,
			serverMqtt.PARA.ucSerPort,
			serverMqtt.PARA.ucSerUsername,
			serverMqtt.PARA.ucSerPassword,
			serverMqtt.PARA.ucTopicSubscribe,
			serverMqtt.PARA.ucTopicPublish,
			serverFtp.PARA.ucSerAdd,
			serverFtp.PARA.ucSerUserName,
			serverFtp.PARA.ucSerPassword,
			serverFtp.PARA.ucSerFilePath,
			serverFtp.PARA.ucSerPort,
			uartModem.ucTraBuffer);			
	if(ucModemProcessFlag==0)
	{
		uartModem.ucTraBuffer[0]=0x00;
		if(searchString(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,(UINT8*)"SUCCESS",7,&uiLoc)==SUCCESS)
		{
			if(getParameterFromJsonString(uartModem.ucRecvBuffer,(UINT8*)"MOBILE_1",meter.PARA.ucAlertMobileNumber,MEMORY_LOC_METER_ALERT_MOBILE_NO_LENGTH)==FAILURE)
			{
				ucErrorFlag=1;
			}
			
			//checkBufferForCommands(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,1);
			
			
			if(ucErrorFlag==0)
			{
				flagsUnit.PARA.ucStatusMeterConfig = 1;	
				writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_METER_CONFIG,flagsUnit.PARA.ucStatusMeterConfig);
			//	writeExtEEPROMArray(MEMORY_LOC_METER,meter.ucArray,MEMORY_LOC_METER_SIZE);
				
			}
		}
	}	
}


void downloadChannelConfig(void)
{
	UINT16 uiLoc;
	UINT8 ucErrorFlag=0;
	UINT8 ucModemProcessFlag=1;
	//if(modem.ucState==MODEM_STATE_POST_DATA)
	{
		modem.ucIMEINumber[15]=0x00;
		uartModem.ucTraBuffer[0]=0x00;
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"REQUEST_TYPE\":\"CONFIG_CHANNEL\",",GENERAL_PURPOSE_BUFF_SIZE);
		
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"IMEI\":\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,modem.ucIMEINumber,GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"}",GENERAL_PURPOSE_BUFF_SIZE);
	}
	
	
	gprsTranferDataToServer4G(&ucModemProcessFlag,
			METER_DATA_TRANSFER_MODE_TCP,
			serverHttp.PARA.ucSerAdd,
			serverHttp.PARA.ucSerPath,
			serverHttp.PARA.ucSerAppName,
			serverHttp.PARA.ucSerPort,
			0,
			serverMqtt.PARA.ucSerAdd,
			serverMqtt.PARA.ucSerPort,
			serverMqtt.PARA.ucSerUsername,
			serverMqtt.PARA.ucSerPassword,
			serverMqtt.PARA.ucTopicSubscribe,
			serverMqtt.PARA.ucTopicPublish,
			serverFtp.PARA.ucSerAdd,
			serverFtp.PARA.ucSerUserName,
			serverFtp.PARA.ucSerPassword,
			serverFtp.PARA.ucSerFilePath,
			serverFtp.PARA.ucSerPort,
			uartModem.ucTraBuffer);		
	if(ucModemProcessFlag==0)
	{
		uartModem.ucTraBuffer[0]=0x00;
		if(searchString(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,(UINT8*)"SUCCESS",7,&uiLoc)==SUCCESS)
		{
			
			if(getParameterFromJsonString(uartModem.ucRecvBuffer,(UINT8*)"NO_OF_CHANNELS",ucGeneralPurposeBuffer,10)==FAILURE)
			{
				ucErrorFlag=1;
			}
			//checkBufferForCommands(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,1);
			if(ucErrorFlag==0)
			{
				flagsUnit.PARA.ucStatusChannelConfig = 1;	
				writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_CHANNEL_CONFIG,flagsUnit.PARA.ucStatusChannelConfig);
				writeExtEEPROMChar(MEMORY_LOC_METER_NO_OF_CHANNELS,meter.PARA.ucNoOfChannels);
			}
		}
	}	
}



void downloadAlarmConfig(void)
{
	UINT16 uiLoc;
	UINT8 ucErrorFlag=0;
	UINT8 ucModemProcessFlag=1;
	//if(modem.ucState==MODEM_STATE_POST_DATA)
	{
		modem.ucIMEINumber[15]=0x00;
		uartModem.ucTraBuffer[0]=0x00;
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"REQUEST_TYPE\":\"CONFIG_ALARMS\",",GENERAL_PURPOSE_BUFF_SIZE);
		
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"IMEI\":\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,modem.ucIMEINumber,GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"}",GENERAL_PURPOSE_BUFF_SIZE);
	}
	
	
	gprsTranferDataToServer4G(&ucModemProcessFlag,
			METER_DATA_TRANSFER_MODE_TCP,
			serverHttp.PARA.ucSerAdd,
			serverHttp.PARA.ucSerPath,
			serverHttp.PARA.ucSerAppName,
			serverHttp.PARA.ucSerPort,
			0,
			serverMqtt.PARA.ucSerAdd,
			serverMqtt.PARA.ucSerPort,
			serverMqtt.PARA.ucSerUsername,
			serverMqtt.PARA.ucSerPassword,
			serverMqtt.PARA.ucTopicSubscribe,
			serverMqtt.PARA.ucTopicPublish,
			serverFtp.PARA.ucSerAdd,
			serverFtp.PARA.ucSerUserName,
			serverFtp.PARA.ucSerPassword,
			serverFtp.PARA.ucSerFilePath,
			serverFtp.PARA.ucSerPort,
			uartModem.ucTraBuffer);			
	if(ucModemProcessFlag==0)
	{
		uartModem.ucTraBuffer[0]=0x00;
		if(searchString(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,(UINT8*)"SUCCESS",7,&uiLoc)==SUCCESS)
		{
			
			if(getParameterFromJsonString(uartModem.ucRecvBuffer,(UINT8*)"NO_OF_ALARMS",ucGeneralPurposeBuffer,10)==FAILURE)
			{
				ucErrorFlag=1;
			}
			
			//checkBufferForCommands(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,1);
			
			if(ucErrorFlag==0)
			{
				flagsUnit.PARA.ucStatusAlarmConfig = 1;	
				writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_ALARM_CONFIG,flagsUnit.PARA.ucStatusAlarmConfig);
			}
		}
	}	
}

void downloadModbusConfig(void)
{
	UINT16 uiLoc;
	UINT8 ucErrorFlag=0;
	UINT8 ucModemProcessFlag=1;
	//if(modem.ucState==MODEM_STATE_POST_DATA)
	{
		modem.ucIMEINumber[15]=0x00;
		uartModem.ucTraBuffer[0]=0x00;
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"REQUEST_TYPE\":\"CONFIG_MODBUS\",",GENERAL_PURPOSE_BUFF_SIZE);
		
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"IMEI\":\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,modem.ucIMEINumber,GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"",GENERAL_PURPOSE_BUFF_SIZE);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"}",GENERAL_PURPOSE_BUFF_SIZE);
	}
	
	
	gprsTranferDataToServer4G(&ucModemProcessFlag,
			METER_DATA_TRANSFER_MODE_TCP,
			serverHttp.PARA.ucSerAdd,
			serverHttp.PARA.ucSerPath,
			serverHttp.PARA.ucSerAppName,
			serverHttp.PARA.ucSerPort,
			0,
			serverMqtt.PARA.ucSerAdd,
			serverMqtt.PARA.ucSerPort,
			serverMqtt.PARA.ucSerUsername,
			serverMqtt.PARA.ucSerPassword,
			serverMqtt.PARA.ucTopicSubscribe,
			serverMqtt.PARA.ucTopicPublish,
			serverFtp.PARA.ucSerAdd,
			serverFtp.PARA.ucSerUserName,
			serverFtp.PARA.ucSerPassword,
			serverFtp.PARA.ucSerFilePath,
			serverFtp.PARA.ucSerPort,
			uartModem.ucTraBuffer);			
	if(ucModemProcessFlag==0)
	{
		uartModem.ucTraBuffer[0]=0x00;
		if(searchString(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,(UINT8*)"SUCCESS",7,&uiLoc)==SUCCESS)
		{
			
			if(getParameterFromJsonString(uartModem.ucRecvBuffer,(UINT8*)"NO_OF_MODBUS_CONFIG",ucGeneralPurposeBuffer,10)==FAILURE)
			{
				ucErrorFlag=1;
			}
			//checkBufferForCommands(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,1);

			if(ucErrorFlag==0)
			{
				flagsUnit.PARA.ucModbusConfigStatus = 1;	
				writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_MODBUS_CONFIG,flagsUnit.PARA.ucModbusConfigStatus);
				writeExtEEPROMChar(MEMORY_LOC_METER_NO_OF_MODBUS,meter.PARA.ucNoOfModbus);
			}
		}
	}	
}