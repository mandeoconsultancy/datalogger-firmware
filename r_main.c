/***********************************************************************************************************************
* DISCLAIMER
* This software is supplied by Renesas Electronics Corporation and is only intended for use with Renesas products.
* No other uses are authorized. This software is owned by Renesas Electronics Corporation and is protected under all
* applicable laws, including copyright laws. 
* THIS SOFTWARE IS PROVIDED "AS IS" AND RENESAS MAKES NO WARRANTIES REGARDING THIS SOFTWARE, WHETHER EXPRESS, IMPLIED
* OR STATUTORY, INCLUDING BUT NOT LIMITED TO WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
* NON-INFRINGEMENT.  ALL SUCH WARRANTIES ARE EXPRESSLY DISCLAIMED.TO THE MAXIMUM EXTENT PERMITTED NOT PROHIBITED BY
* LAW, NEITHER RENESAS ELECTRONICS CORPORATION NOR ANY OF ITS AFFILIATED COMPANIES SHALL BE LIABLE FOR ANY DIRECT,
* INDIRECT, SPECIAL, INCIDENTAL OR CONSEQUENTIAL DAMAGES FOR ANY REASON RELATED TO THIS SOFTWARE, EVEN IF RENESAS OR
* ITS AFFILIATES HAVE BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.
* Renesas reserves the right, without notice, to make changes to this software and to discontinue the availability 
* of this software. By using this software, you agree to the additional terms and conditions found by accessing the 
* following link:
* http://www.renesas.com/disclaimer
*
* Copyright (C) 2011, 2021 Renesas Electronics Corporation. All rights reserved.
***********************************************************************************************************************/

/***********************************************************************************************************************
* File Name    : r_main.c
* Version      : CodeGenerator for RL78/G13 V2.05.06.02 [08 Nov 2021]
* Device(s)    : R5F100PL
* Tool-Chain   : CA78K0R
* Description  : This file implements main function.
* Creation Date: 18-06-2025
***********************************************************************************************************************/

/***********************************************************************************************************************
Pragma directive
***********************************************************************************************************************/
/* Start user code for pragma. Do not edit comment generated here */
/* End user code. Do not edit comment generated here */

/***********************************************************************************************************************
Includes
***********************************************************************************************************************/
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"
#include "r_cg_intc.h"
#include "r_cg_serial.h"
#include "r_cg_adc.h"
#include "r_cg_timer.h"
#include "r_cg_wdt.h"
#include "r_cg_rtc.h"
/* Start user code for include. Do not edit comment generated here */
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
#include "logger.h"
#include "logger_internet.h"
#include "rtc.h"
#include "spi.h"
#include "flash.h"
#include "rtc.h"
#include "clock.h"
#include "mcp3422.h"
#include "modbus.h"
/* End user code. Do not edit comment generated here */
#include "r_cg_userdefine.h"

/***********************************************************************************************************************
Global variables and functions
***********************************************************************************************************************/
/* Start user code for global. Do not edit comment generated here */
UINT8 ucTempA,ucTempB,ucFlashID;
UINT8 ucRS485Status,ucRS485RespStat;
UINT8 ucaTempA25[25];
UINT16 uiTempA,uiTempB;
F32 fFloatA,fFloatB,fRS485Value;


UINT8 ucTempArrayA[100]={9,8,8,6,4,3,4,1,6,9,9,1,6,1,3,4,1,6,0,9,9,9,9,9,9,0,0,0,0,1};
UINT8 ucTempArrayB[50];

F32 fSensorVoltage[10];
UINT16 uiTimerValue[10];
UINT8 ucSensorReadingCounter=0;



float pressureValues[50];

void deepSleepTest();
void testJig();

/* End user code. Do not edit comment generated here */
void R_MAIN_UserInit(void);

/***********************************************************************************************************************
* Function Name: main
* Description  : This function implements main function.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void main(void)
{
    R_MAIN_UserInit();
    /* Start user code. Do not edit comment generated here */
    
    
    
    
    system.uiSleepTimerSeconds=0;
    system.ulPulseCounter=0;
    system.ucFlagRTCInterrupt=0;
    
    system.ucFlagPowerONModem=0;
    system.ucFlagPowerONBluetooth=0;
    system.ucFlagPowerONAnalog=0;
    system.ucFlagSendSMSAlert=0;
    system.ucFlagXmitNow=0;
    system.ucFlagRTCSynced=0;

    startUARTDebug();
    flagsDebug.ucDebugMode=DEBUG_MODE_OFF;
    //flagsDebug.ucDebugMode=DEBUG_MODE_ALL;

    copyString(modem.ucIMEINumber,15,(UINT8C*)"861919084504942");


        sRTC.ucDate=25;
	sRTC.ucMonth=11;
	sRTC.ucYear=25;
	sRTC.ucHours=15;
	sRTC.ucMinutes=22;
	sRTC.ucSeconds=00;
	writeRTC();

    readRTC();

    readStoredConfigs();//read all the stored config
    btSetName();

    //fetchAndSaveIMEI(); /* get real IMEI from modem and save to EEPROM if not already stored */
    writeExtEEPROMArray(MEMORY_LOC_IMEI, modem.ucIMEINumber, MEMORY_LOC_IMEI_SIZE);


    system.uiScanTimerSeconds=50000;
    system.uiLogTimerSeconds=50000;
    system.uiTransmitTimerMinutes=0;
    system.ucDataTransmitMaxdDurationMin=0;
    system.ucDataTransmitMaxdDurationMinExtWakeup=0;
    system.ucFlagPowerUpSendData=0;
    
    
    
    //delete
    /*
   	//system.ucFlagDataTransmitAndMaxMin=meter.PARA.ucMaxTranmissionInverwal;
    	system.ucFlagPowerONBluetooth=1;
    	flagsDebug.ucDebugMode=DEBUG_MODE_ALL;
	meter.PARA.uiScanningInterwalSec=15;
	 meter.PARA.ucDataTransferMode=METER_DATA_TRANSFER_MODE_MQTT;
	 copyString(serverMqtt.PARA.ucSerAdd,     MEMORY_LOC_MQTT_SERVER_ADDRESS_SIZE,  (UINT8*)"yaganvina.in");
	 copyString(serverMqtt.PARA.ucSerPort,    MEMORY_LOC_MQTT_SERVER_PORT_SIZE,     (UINT8*)"1883");
	 copyString(serverMqtt.PARA.ucSerUsername,MEMORY_LOC_MQTT_SERVER_USERNAME_SIZE, (UINT8*)"rxlog");
	 copyString(serverMqtt.PARA.ucSerPassword,MEMORY_LOC_MQTT_SERVER_PASSWORD_SIZE, (UINT8*)"realix");
	 copyString(serverMqtt.PARA.ucTopicPublish,   MEMORY_LOC_MQTT_SERVER_TOPIC_PUB_SIZE, (UINT8*)"2chlog/data");
	 copyString(serverMqtt.PARA.ucTopicSubscribe, MEMORY_LOC_MQTT_SERVER_TOPIC_SUB_SIZE, (UINT8*)"2chlog/cmd");
	meter.PARA.uiLoggingInterwalSec=900;
    */
    //end delete
    
    
    BOOSTER_POWER=BOOSTER_POWER_OFF;
   
    //getAllAnalogValues();
    debugSendStr((UINT8C*)"\r\n------------Main loop---------------");
    
   
    //delete
    //meter.PARA.ucMaxTranmissionInverwal=5;

    if(flagsUnit.PARA.ucInstallationState == INSTALLATION_STATE_NOT_INSTALLED)
    {
        debugSendStr((UINT8C*)"\r\nNOT INSTALLED - going to sleep");
        shutdownUARTRS485();
        shutdownUARTModem();
        shutdownUARTBluetooth();
        shutDownADCModules();
        R_TAU0_Channel0_Stop();
        LED_STATUS=LED_OFF;
        system.ucFlagPowerStatus=LOGGER_STATUS_SLEEP;
    }
    else
        system.ucFlagPowerStatus=LOGGER_STATUS_FULL_OPERATION;
    system.ucDataTransmitMaxdDurationMinExtWakeup=meter.PARA.ucMaxTranmissionInverwal;
    system.ucFlagPowerUpSendData=1;

   
   //delete
   //dataStorage.PARA.ulPacketCounterWrite=0;
   //dataStorage.PARA.ulPacketCounterSend=0;
    
    
	while(1)
	{
	    R_WDT_Restart();   
	    switch(system.ucFlagPowerStatus)
	    {
		    
		case LOGGER_STATUS_SLEEP:
		
			system.ucDataTransmitMaxdDurationMin=0;
			system.ucDataTransmitMaxdDurationMinExtWakeup=0;
			goToLowPower(LOGGER_SLEEP_DURATION_MAX);
			if(flagsUnit.PARA.ucInstallationState == INSTALLATION_STATE_NOT_INSTALLED
			   && system.ucFlagPowerStatus != LOGGER_STATUS_POWER_UP_FULL)
			{
				system.ucFlagAcqdataFlag = 0;
				debugSendStr((UINT8C*)"\r\nSLEEP : NOT INSTALLED");
				break;
			}
			if ( (system.ucFlagAcqdataFlag==1) || (system.ucFlagPowerStatus==LOGGER_STATUS_POWER_UP_FULL) )
			{
				
				R_TAU0_Channel0_Start();

				if(system.ucFlagAcqdataFlag==1 && system.ucFlagPowerStatus!=LOGGER_STATUS_POWER_UP_FULL)
				{
					system.uiSleepTimerSeconds=0;
					system.ucFlagPowerStatus=LOGGER_STATUS_ACQ_DATA;
				}
				system.ucFlagAcqdataFlag=0;
			}
		
			readRTC();
//			if(flagsDebug.ucDebugAll==TRUE)
//			{	
//				startUARTBluetooth();
//				sendRtcViaDebug();
//			}
			
			
		break;
		
		case LOGGER_STATUS_ACQ_DATA:

				if(system.uiSleepTimerSeconds >= LOGGER_MAX_AWAKE_SEC)
				{
					system.uiScanTimerSeconds=0;
					system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
					break;
				}
				system.ucFlagAcqdataFlag=0;
				startUARTModem();
				scanData();

				if(system.ucFlagRTCSynced==0)
				{
					powerUp();
					/* If BT is active (e.g. a previous BT session left it on),
					   process any pending command immediately after the modem step. */
					if(uartBluetooth.ucReceiveFlag==1 && system.ucFlagPowerONBluetooth)
					{
						uartBluetooth.ucReceiveFlag=0;
						LED_STATUS=LED_ON;
						checkBufferForCommands(uartBluetooth.ucRecvBuffer, UART_BLUETOOTH_REC_BUFFER_SIZE, 1);
						LED_STATUS=LED_OFF;
					}
					/* Preserve a concurrent reed-switch wake: if the ISR fired
					   during scanData()/powerUp(), honour it by letting the next
					   iteration enter POWER_UP_FULL.  Shut down the modem first so
					   BT_WAIT starts with a clean UART state (ucModemRestarted=1).
					   If RTC still not synced after powerUp() (blocking modem reset
					   used the single call), switch to FULL_OPERATION so the modem
					   init can complete across multiple loop iterations without
					   sleeping — otherwise the board loops in ACQ_DATA → reset →
					   POWER_DOWN → sleep indefinitely. */
					if(system.ucFlagPowerStatus == LOGGER_STATUS_POWER_UP_FULL)
						shutdownUARTModem();
					else if(system.ucFlagRTCSynced==0)
						system.ucFlagPowerStatus=LOGGER_STATUS_FULL_OPERATION;
					else
						system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
				}
				else
				{
					checkIfItsTimeForDataTransmission();
					if(system.ucDataTransmitMaxdDurationMin!=0 || system.ucFlagSendSMSAlert)
					{
						if(system.ucDataTransmitMaxdDurationMin!=0)
						{
							// If no stored packets are waiting, force-save the current scan
							// readings so transmitData() always has something to send when
							// the periodic timer fires.
							if(dataStorage.PARA.ulPacketCounterWrite==dataStorage.PARA.ulPacketCounterSend)
								saveChannelDataToFlash();
						}
						system.ucFlagPowerStatus=LOGGER_STATUS_TRANSMIT;
					}
					else
						system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
				}
		
		
		break;
		
		
		case LOGGER_STATUS_TRANSMIT:

			if(system.uiSleepTimerSeconds >= LOGGER_MAX_AWAKE_SEC)
			{
				system.uiScanTimerSeconds=0;
				system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
				break;
			}

			if(system.ucFlagAcqdataFlag==1)
			{
				system.ucFlagAcqdataFlag=0;
				readRTC();
				//log data
				scanData();

			}

			if(system.ucDataTransmitMaxdDurationMin==0 && system.ucFlagSendSMSAlert==0)
			{
				if(system.ucFlagPowerONBluetooth)
				{
					/* BT session is active — return to BT_WAIT so the app can
					   issue further commands or let the 30 s timeout expire. */
					system.uiSleepTimerSeconds=0;
					system.ucFlagPowerStatus=LOGGER_STATUS_BT_WAIT;
				}
				else
				{
					system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
				}
			}


			system.ucFlagConfigDownload=0;
			if(system.ucFlagSendSMSAlert)
				sendSMSAlert();
			else
				transmitData();

		break;
		
		
		
		
		
		
		case LOGGER_STATUS_POWER_DOWN:

			if(flagsDebug.ucDebugMode != DEBUG_MODE_OFF)
			{
				debugSendStr((UINT8C*)"\r\n going to sleep ");
			}

			shutdownUARTRS485();
			shutdownUARTModem();
			if(system.ucFlagPowerONBluetooth)
			{
				/* debugSendStr() is byte-by-byte blocking, so the text has
				   already left the RL78 UART shift register.  The HC-06 module
				   still needs a moment to forward those bytes over its RF link
				   before we cut its power. */
				delayMs(100);
			}
			shutdownUARTBluetooth();
			shutDownADCModules();
			R_TAU0_Channel0_Stop();
			system.ucDataTransmitMaxdDurationMin=0;
			system.ucDataTransmitMaxdDurationMinExtWakeup=0;
			LED_STATUS=LED_OFF;
			/* Preserve a concurrent reed-switch wake: the INTC8 ISR may have
			   set POWER_UP_FULL while POWER_DOWN was executing.  Do not
			   overwrite it with SLEEP — let the next iteration honour the wake. */
			if(system.ucFlagPowerStatus != LOGGER_STATUS_POWER_UP_FULL)
				system.ucFlagPowerStatus=LOGGER_STATUS_SLEEP;
			system.ucDataTransmitMaxdDurationMinExtWakeup=0;
			system.ucDataTransmitMaxdDurationMin=0;
			
		
		
		break;
		
		case LOGGER_STATUS_POWER_UP_FULL:
		{
			UINT8 ucBlink;
			R_TAU0_Channel0_Start();
			/* Modem may still be running if we reached here directly from
			   FULL_OPERATION or ACQ_DATA (reed-switch fired mid-session).
			   Stop it cleanly so UART2 is silent during BT_WAIT and so
			   ucModemRestarted=1 is set for the next modem session. */
			if(system.ucFlagPowerONModem)
				shutdownUARTModem();
			MODEM_PWR=MODEM_PWR_ENABLE;   /* 3.9V rail: HC-06 VCC — modem UART not started */
			startUARTBluetooth();

			debugSendStr((UINT8C*)"\r\n Woke up on switch");

			for(ucBlink=0; ucBlink<3; ucBlink++)
			{
				LED_STATUS=LED_ON;
				delayMs(100);
				LED_STATUS=LED_OFF;
				delayMs(100);
			}

			system.uiSleepTimerSeconds=0;
			debugSendStr((UINT8C*)"\r\n BT ready - send commands (60s timeout)");
			system.ucFlagPowerStatus=LOGGER_STATUS_BT_WAIT;
		}
		break;
			
		
		
		case LOGGER_STATUS_FULL_OPERATION:

			if(system.uiSleepTimerSeconds >= LOGGER_MAX_AWAKE_SEC)
			{
				system.uiScanTimerSeconds=0;
				system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
				break;
			}
			//delete
			//system.ucDataTransmitMaxdDurationMinExtWakeup=meter.PARA.ucMaxTranmissionInverwal;

			if(flagsUnit.PARA.ucStatusRegistration!=1)
			{
				imieRegisrations();
				system.ucFlagConfigDownload=1;
				system.ucDataTransmitMaxdDurationMinExtWakeup=meter.PARA.ucMaxTranmissionInverwal ? meter.PARA.ucMaxTranmissionInverwal : 10;
			}
			else if(flagsUnit.PARA.ucStatusServerConfig!=1)
			{
				downloadServerConfig();
				system.ucFlagConfigDownload=1;
				system.ucDataTransmitMaxdDurationMinExtWakeup=meter.PARA.ucMaxTranmissionInverwal ? meter.PARA.ucMaxTranmissionInverwal : 10;
			}
			else if(flagsUnit.PARA.ucStatusMeterConfig!=1)
			{
				downloadMeterConfig();
				system.ucFlagConfigDownload=1;
				system.ucDataTransmitMaxdDurationMinExtWakeup=meter.PARA.ucMaxTranmissionInverwal ? meter.PARA.ucMaxTranmissionInverwal : 10;
			}
			else if(flagsUnit.PARA.ucStatusChannelConfig!=1)
			{
				downloadChannelConfig();
				system.ucFlagConfigDownload=1;
				system.ucDataTransmitMaxdDurationMinExtWakeup=meter.PARA.ucMaxTranmissionInverwal ? meter.PARA.ucMaxTranmissionInverwal : 10;
			}
			else if(flagsUnit.PARA.ucStatusAlarmConfig!=1)
			{
				downloadAlarmConfig();
				system.ucFlagConfigDownload=1;
				system.ucDataTransmitMaxdDurationMinExtWakeup=meter.PARA.ucMaxTranmissionInverwal ? meter.PARA.ucMaxTranmissionInverwal : 10;
			}
			else if(flagsUnit.PARA.ucModbusConfigStatus!=1)
			{
				downloadModbusConfig();
				system.ucFlagConfigDownload=1;
				system.ucDataTransmitMaxdDurationMinExtWakeup=meter.PARA.ucMaxTranmissionInverwal ? meter.PARA.ucMaxTranmissionInverwal : 10;
			}
			else if(system.ucFlagPowerUpSendData==1)
			{
				powerUp();
				
			}
			else if(system.ucDataTransmitMaxdDurationMin!=0)
			{
				transmitData();	
				system.ucFlagConfigDownload=0;
			}
		
			
			if(uartBluetooth.ucReceiveFlag==1)
			{
				uartBluetooth.ucReceiveFlag=0;
				system.uiSleepTimerSeconds=0;
				LED_STATUS=LED_ON;
				checkBufferForCommands(uartBluetooth.ucRecvBuffer,UART_BLUETOOTH_REC_BUFFER_SIZE,1);
				LED_STATUS=LED_OFF;
			}

			if(system.ucFlagAcqdataFlag==1)
			{
				system.ucFlagAcqdataFlag=0;
				readRTC();
				//log data
				scanData();
				checkIfItsTimeForDataTransmission();
			}
			
			//goback to sleep mode once the data tranmissin is complete
			/* Do not override POWER_UP_FULL: the reed-switch ISR may have fired
			   between modem steps and the app is waiting for BT_WAIT. */
			if( ( (system.ucDataTransmitMaxdDurationMinExtWakeup==0) ||
			      (system.ucFlagPowerUpSendData==0 && system.ucDataTransmitMaxdDurationMin==0) ) &&
			    system.ucFlagPowerStatus != LOGGER_STATUS_POWER_UP_FULL )
			{
				system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
			}
		
			
		break;
		
		
		case LOGGER_STATUS_BT_WAIT:

			if(uartBluetooth.ucReceiveFlag==1)
			{
				uartBluetooth.ucReceiveFlag=0;
				system.uiSleepTimerSeconds=0;
				LED_STATUS=LED_ON;
				checkBufferForCommands(uartBluetooth.ucRecvBuffer,UART_BLUETOOTH_REC_BUFFER_SIZE,1);
				LED_STATUS=LED_OFF;
			}

			if(system.ucFlagSendSMSAlert)
			{
				startUARTModem();
				system.ucFlagAcqdataFlag=0;
				system.ucFlagPowerStatus=LOGGER_STATUS_TRANSMIT;
			}
			else if(system.ucFlagXmitNow)
			{
				system.ucFlagXmitNow=0;
				startUARTModem();
				system.ucFlagAcqdataFlag=0;
				system.ucFlagPowerStatus=LOGGER_STATUS_TRANSMIT;
			}
			else if(system.uiSleepTimerSeconds>=LOGGER_BT_WAIT_TIMEOUT_SEC)
			{
				system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
			}

		break;


		default:

			 system.ucFlagPowerStatus=LOGGER_STATUS_SLEEP;

		break;
		    
		    
	    }
    }
    /* End user code. Do not edit comment generated here */
}

/***********************************************************************************************************************
* Function Name: R_MAIN_UserInit
* Description  : This function adds user code before implementing main function.
* Arguments    : None
* Return Value : None
***********************************************************************************************************************/
void R_MAIN_UserInit(void)
{
    /* Start user code. Do not edit comment generated here */
    EI();
    
    R_TAU0_Channel0_Start();
    
    R_RTC_Create();
    R_RTC_Start();
    
    
   // 	RTCC0 |= _08_RTC_24HOUR_SYSTEM;
    
        EEPROM_POWER_STATUS=EEPROM_POWER_STATUS_ON;
    
    	LED_STATUS = LED_ON;
	delayMs(100);
	LED_STATUS = LED_OFF;
	delayMs(100);
	LED_STATUS = LED_ON;
	delayMs(100);
	LED_STATUS = LED_OFF;
	delayMs(100);
	LED_STATUS = LED_ON;
	delayMs(100);
	LED_STATUS = LED_OFF;
	delayMs(100);
	LED_STATUS = LED_ON;
	delayMs(100);
	LED_STATUS = LED_OFF;
	delayMs(100);
	
	MODEM_PWR=MODEM_PWR_ENABLE;
    	BLUETOOTH_POWER=1;
    
	startADCModule();    
	startUARTBluetooth();
	startUARTModem();
	startUARTRS485();
	
	R_INTC8_Start(); //wakeup
	R_INTC7_Start(); //external pulse
	
	R_IICA0_Create();
	
	
	flashInit();
    
	flashReadID(&flash);//flash ID
	
    /* End user code. Do not edit comment generated here */
}

/* Start user code for adding. Do not edit comment generated here */



void deepSleepTest()
{
	UINT8 ucCntr=0;
	for(ucCntr=0;ucCntr<25;ucCntr++)
	{
		LED_STATUS=LED_ON;
		delayMs(50);
		LED_STATUS=LED_OFF;		
		delayMs(50);
	}
	shutdownUARTRS485();
	shutdownUARTModem();
	shutdownUARTBluetooth();
	shutDownADCModules();
	R_TAU0_Channel0_Stop();
	system.ucDataTransmitMaxdDurationMin=0;
	LED_STATUS=LED_OFF;
	system.ucFlagPowerStatus=LOGGER_STATUS_SLEEP;
	R_RTC_Stop();
    while(1)
    {
	    R_WDT_Restart();
	    goToLowPower(LOGGER_SLEEP_DURATION_MAX);
	    R_TAU0_Channel0_Start();
	    //	LED_STATUS=LED_ON;
	//	delayMs(50);
	//		LED_STATUS=LED_OFF;
//			delayMs(100);
    }
    



}

void testJig()
{
	    
     flagsDebug.ucDebugMode=DEBUG_MODE_ALL;
     while(1)
     {
	
	  
	  R_WDT_Restart();  
	  getPressureValue();
	  
	  
	  getCurrentValue();
	  getOnSupplyVolts();
	  
	 

	  ucRS485Status=1;
	  processRS485Packet(&ucRS485Status,1, 6, 3, 8, 0, 1,1500,2,3,0, &ucRS485RespStat, &fRS485Value,2);
	  if(ucRS485Status==0)
	  {
	  
	  

		  
	  }if(sRTC.ucSeconds!=sRTC.ucPreSeconds)
	  {
		  debugSendStr((UINT8C*)"\r\n\r\nPre   V  : ");
		  debugSendFloat(analog.fPressureIntVolts,5,5);
		  debugSendStr((UINT8C*)", Pre : ");
		  debugSendFloat(analog.fPressure,5,5);
		  debugSendStr((UINT8C*)"\r\n4-20ma V : ");
		  debugSendFloat(analog.fCurrentIntVolts,5,3);
		  debugSendStr((UINT8C*)", mA : ");
		  debugSendFloat(analog.fCurrent,5,3);
		  debugSendStr((UINT8C*)"\r\nPulse Cntr : ");
		  debugSendLong(system.ulPulseCounter,5);
		  debugSendStr((UINT8C*)"\r\nRS485 Value  : ");
		  debugSendFloat(fRS485Value,5,5);
		  debugSendStr((UINT8C*)"\r\nWake up pin  : ");
		  debugSendLong(P7.4,1);
		  debugSendStr((UINT8C*)"\r\nSupply Volts  : ");
		  debugSendFloat(analog.fBatteryVolts,2,2);
		  sRTC.ucPreSeconds=sRTC.ucSeconds;
	  }
	  delayMs(100);
	  readRTC();
	  
	  
     }
}



/* End user code. Do not edit comment generated here */
