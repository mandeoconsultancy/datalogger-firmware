#include "modem.h"
#include "rtc.h"
#include "global.h"
#include "generalFunctions.h"
#include "memory.h"
#include "eeprom.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_wdt.h"
#include "uart.h"
#include "iomap.h"
#include "logger.h"
#include "lowPower.h"
#include "clock.h"
#include "logger.h"
#include "delay.h"

MODEM modem;

/* Set to 1 by MODEM_STATE_RESET / MODEM_STATE_SMS_RESET after hardware modem
   reset, cleared on the first subsequent processModemCmd call.  Prevents stale
   internal state (STATE_WAIT_AFTER_RESP / STATE_WAIT_FOR_RESP from a previous
   partial run) from causing an immediate spurious timeout → second reset. */
static UINT8 ucPMCResetPending = 0;
static UINT8 ucTowerIdBuf[MEMORY_LOC_TOWER_ID_SIZE];
static UINT8 ucFlagLocationPostInProgress = 0;
static UINT8 ucGpsRestartPending = 0;
static UINT32 ulLocationFixEpoch = 0;

static void extractCsvField(UINT8* pucSrc, UINT8 ucFieldIdx, UINT8* pucOut, UINT8 ucMaxLen)
{
	UINT8 ucField = 0, ucIdx = 0;
	while (*pucSrc && ucField < ucFieldIdx) { if (*pucSrc++ == ',') ucField++; }
	while (*pucSrc && *pucSrc != ',' && *pucSrc != '\r' && *pucSrc != '\n' && ucIdx < (UINT8)(ucMaxLen - 1))
		pucOut[ucIdx++] = *pucSrc++;
	pucOut[ucIdx] = 0x00;
}

void gprsTranferDataToServer4G(UINT8* pucSMSStart,
UINT8 ucTranserMode,
UINT8* pucServerAddress,
UINT8* pucServerPath,
UINT8* pucServerApplication,
UINT8* pucServerPort,
UINT16 ulPendingFiles,
UINT8* pucMQTTServer,
UINT8* pucMQTTPort,
UINT8* pucMQTTUsername,
UINT8* pucMQTTPassword,
UINT8* pucMQTTTopicSub,
UINT8* pucMQTTTopicPub,
UINT8* pucFTPServerAddress,
UINT8* pucFTPServerUsername,
UINT8* pucFTPServerPassword,
UINT8* pucFTPServerPath,
UINT8* pucFTPServerPort,
UINT8* pucData)
{
	static UINT8 ucState=MODEM_STATE_CHECK_MODEM;
	static UINT8 ucRetryCntr=0;
	static UINT8 ucErrorRespCntr=0;
	static UINT8 ucResetCounterF=0;
	static UINT8 ucNoSIMRetryCntr=0;
	UINT16 uiLoc;
	UINT8 ucSMCmd=0;
	UINT8 ucStatus=0;
	UINT16 uiCntr=1;
	
	
	
	
	if(system.ucModemRestarted)
	{
		system.ucModemRestarted=0;
		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
		{
			debugSendStr((UINT8C*)"\rGPRS4G : modem restart, prev state=");
			debugSendLong(ucState,3);
			debugSendStr((UINT8C*)" -> RESET");
		}
		ucResetCounterF=0;
		ucState=MODEM_STATE_RESET;
	}
	if(system.ucFlagPowerONModem==0)
	{
		startUARTModem();
		ucResetCounterF=0;
		ucState=MODEM_STATE_RESET;
	}
	
	if(*pucSMSStart==0)
	{
		
		ucRetryCntr=0;
		ucNoSIMRetryCntr=0;
		//ucDataTransferSuccess=0;

		return;
	}
	
	modem.ucState=ucState;
	if(modem.ucStateMax<modem.ucState)
		modem.ucState=modem.ucState;
	
	if(ucErrorRespCntr>100)
	{
		ucState=MODEM_STATE_RESET;
		ucErrorRespCntr=0;
	}	
	switch (ucState)
	{
		case MODEM_STATE_RESET:
			modem.ucNetworkStatus=0;
			modem.ucErrorRespCntr=0;
			modem.ucSIMStatus=0;
			modem.ucGPRSConStatus=0;

			debugSendStr((UINT8C*)"\rGPRS4G : resetModem");
			if (resetModem() == SUCCESS)   /* SUCCESS=0, so must compare explicitly */
			{
				/* Reset the timer so processModemCmd's STATE_WAIT_FOR_RESP
				   starts fresh, and request a state flush so any stale
				   internal state (from before the hardware reset) is
				   discarded before the first AT command is sent. */
				uartModem.uiTimerMs = 0;
				ucPMCResetPending   = 1;
				ucResetCounterF++;
				if(ucResetCounterF >= 3)
				{
					/* Modem not responding after 3 reset attempts - give up */
					ucResetCounterF = 0;
					*pucSMSStart = 0;
					debugSendStr((UINT8C*)"\rGPRS4G : modem not responding - giving up");
				}
				else
				{
					ucState = MODEM_STATE_CHECK_MODEM;
				}
			}
			/* else: reset still in progress, stay in RESET */

		break;
		
		case MODEM_STATE_CHECK_MODEM:
		{
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,1000,0,
			(UINT8*)"AT\r\n",
			(UINT8*)"OK",(UINT8*)"",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rMODEM : AT",
			(UINT8*)"OK",(UINT8*)"",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucResetCounterF=0;
					ucState=MODEM_STATE_ENABLE_ERROR_MODE;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;

		case MODEM_STATE_ENABLE_ERROR_MODE:
		
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,1000,0,
			(UINT8*)"AT+CMEE=1\r\n",
			(UINT8*)"OK",(UINT8*)"",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rMODEM : ENA ERR MODE",(UINT8*)"OK",(UINT8*)"",
			(UINT8*)"",BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_GET_IMIE;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;
		
		case MODEM_STATE_GET_IMIE:
		
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,1000,100,
			(UINT8*)"AT+GSN\r\n",
			(UINT8*)"OK",(UINT8*)"",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rMODEM : IMIE",(UINT8*)"OK",(UINT8*)"",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
					{
						debugSendStr( (UINT8*) "\r GPRS4G driver -> IMIE");
					}
					
					for(ucStatus=0;ucStatus< 15;ucStatus++)
					{
						modem.ucIMEINumber[ucStatus] = uartModem.ucRecvBuffer[uiLoc-19+ucStatus];
						if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
						{
							debugSendChar(modem.ucIMEINumber[ucStatus]);
						}
	
					}
					modem.ucIMEINumber[15]=0x00;
					ucState=MODEM_STATE_CHECK_SIM;
					
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;
		
		case MODEM_STATE_CHECK_SIM:
		{
			
			modem.ucNetworkStatus=0;
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,100,
			(UINT8*)"AT+CPIN?\r\n",
			(UINT8*)"READY",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rMODEM : CHECK SIM",(UINT8*)"DETECTED",(UINT8*)"NOT FOUND",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_MODEM_COMMAND_PRE;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					/* +CME ERROR: 10 — no SIM card present */
					ucNoSIMRetryCntr++;
					if(ucNoSIMRetryCntr>=3)
					{
						debugSendStr((UINT8C*)"\rMODEM : No SIM - sleeping");
						ucNoSIMRetryCntr=0;
						/* Signal "no SIM" on the status LED:
						   one brief flash then one longer flash. */
						LED_STATUS=LED_ON;
						delayMs(100);
						LED_STATUS=LED_OFF;
						delayMs(200);
						LED_STATUS=LED_ON;
						delayMs(400);
						LED_STATUS=LED_OFF;
						ucState=MODEM_STATE_CHECK_MODEM;
						*pucSMSStart=0;
						system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
					}
					else
					{
						ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
						uartModem.uiTimerMs=0;
					}
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					UARTSendStr(UART_PORT_MODEM,(UINT8C*)"AT+CSMINS=1\r\n");
					ucState=MODEM_STATE_RESET;
					uartModem.uiTimerMs=0;
				}
			}
	
		}
		break;
		
		
		case MODEM_STATE_MODEM_COMMAND_PRE:
		{
			UINT32 ulTempAf;			
			getStrLength(modemSetupSettings.PARA.ucModemSetupSettingsPre,&ulTempAf);
			if(ulTempAf<5) 
			{
				ucState=MODEM_STATE_CHECK_CONNECTION;
				break;
			}
			
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,1000,0,
			modemSetupSettings.PARA.ucModemSetupSettingsPre,
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rMODEM : Modem setup cmd Pre",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_CHECK_CONNECTION;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_CHECK_CONNECTION;
					uartModem.uiTimerMs=0;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_CHECK_CONNECTION;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;
		
		case MODEM_STATE_CHECK_CONNECTION:
		{
			
			modem.ucSIMStatus=1;
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,1000,0,
			(UINT8*)"AT+CREG?\r\n",
			(UINT8*)"0,1",(UINT8*)"0,5",(UINT8*)"",
			NO_OF_RETRY_30,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rMODEM : NW CONN",(UINT8*)"CONN",(UINT8*)"ROAMING",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_SETUP_TIME_SYNC;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_SETUP_TIME_SYNC;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}

		}
		break;

		case MODEM_STATE_SETUP_TIME_SYNC:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,3000,0,
			(UINT8*)"AT+CTZU=1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			0,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rMODEM : TIME SYNC CFG",(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				ucState=MODEM_STATE_ENABLE_SMS_RECP;
			}
		break;

		case MODEM_STATE_ENABLE_SMS_RECP:

			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,1000,0,
			(UINT8*)"AT+QURCCFG=\"urcport\",\"uart1\"\r\n",
			(UINT8*)"OK",(UINT8*)"",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rMODEM : ENA SMS_RECP",(UINT8*)"OK",(UINT8*)"",
			(UINT8*)"",BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_ENABLE_SMS_RECP_EXT;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;
		
		case MODEM_STATE_ENABLE_SMS_RECP_EXT:
		

			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,1000,0,
			(UINT8*)"AT+CSCS=\"IRA\"\r\n",
			(UINT8*)"OK",(UINT8*)"",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rMODEM : ENA SMS_RECP",(UINT8*)"OK",(UINT8*)"",
			(UINT8*)"",BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					if(ucTranserMode==METER_DATA_TRANSFER_MODE_FTP)
						ucState=MODEM_STATE_DEACTIVATE_CONTEXT;
					else
						ucState=MODEM_STATE_CON_PARA_HTTP_SERVER_CONTEXT_ID;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;


		case MODEM_STATE_WAIT_BEFORE_NEXT_RESET:
		{
			if(uartModem.uiTimerMs< MODEM_MS_WAIT_BEFORE_RESET)
				return;
				
			uartModem.uiTimerMs=0;
			ucState=MODEM_STATE_RESET;
			
		}
		break;
		
		case MODEM_STATE_CON_PARA_HTTP_SERVER_CONTEXT_ID:
		{
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,5000,
			(UINT8*)"AT+QHTTPCFG=\"contextid\",1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_6,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,(UINT8*)"\rMODEM : HTTPCFG contextid ",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_CON_PARA_HTTP_SERVER_RESPONSE_HEADER;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}

		}
		break;
		
		
		case MODEM_STATE_CON_PARA_HTTP_SERVER_RESPONSE_HEADER:
		{
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QHTTPCFG=\"responseheader\",1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_6,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,(UINT8*)"\rMODEM : HTTPCFG responseheader ",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucErrorRespCntr++;
					ucState = meter.PARA.ucUseTLS ? MODEM_STATE_HTTPS_CERT_CHECK
					                              : MODEM_STATE_DEACTIVATE_CONTEXT;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}

		}
		break;

		// ---- HTTPS certificate check / upload (states 123-126, 138) ----

		case MODEM_STATE_HTTPS_CERT_CHECK:
		{
			/* No AT command needed — CERT_SOURCE fully determines the action.
			   NEW_FILE_RECEIVED: delete old modem cert then upload from EEPROM.
			   UNKNOWN / UPLOADED_TO_MODEM: skip upload, go straight to SSL config. */
			UINT8 ucCertSrc;
			readExtEEPROMChar(MEMORY_LOC_CERT_SOURCE,&ucCertSrc);
			if(ucCertSrc==CERT_SOURCE_NEW_FILE_RECEIVED)
				ucState=MODEM_STATE_HTTPS_CERT_DELETE;
			else
				ucState=MODEM_STATE_HTTPS_CERT_CFG_CACERT;
		}
		break;

		case MODEM_STATE_HTTPS_CERT_DELETE:
		{
			/* Delete any existing cacert.pem from modem UFS.
			   Ignore ERROR (file may not exist) — always proceed to upload. */
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QFDEL=\"cacert.pem\"\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : HTTPS cert QFDEL",
			(UINT8*)"deleted",(UINT8*)"no file",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
				ucState=MODEM_STATE_HTTPS_CERT_UPLOAD_CMD;
		}
		break;

		case MODEM_STATE_HTTPS_CERT_UPLOAD_CMD:
		{
			UINT16 uiCertLen;
			UINT32 ulTempAf;
			UINT16 uiIdx;
			UINT8 ucByte;
			readExtEEPROMInt(MEMORY_LOC_CERT_LEN,&uiCertLen);
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QFUPL=\"cacert.pem\",",GENERAL_PURPOSE_BUFF_SIZE);
			getStrLength(ucGeneralPurposeBuffer,&ulTempAf);
			intToASCIIStr((UINT32)uiCertLen,4,10,&ucGeneralPurposeBuffer[ulTempAf]);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)",30\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"CONNECT",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,(UINT8*)"\rMODEM : HTTPS cert QFUPL",
			(UINT8*)"CONNECT",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					clearGPRSRecBuffer();
					uartModem.uiTimerMs=0;
					for(uiIdx=0; uiIdx<uiCertLen; uiIdx++)
					{
						readExtEEPROMChar((UINT16)(MEMORY_LOC_CERT_DATA+uiIdx),&ucByte);
						GPRSSendChar(ucByte);
					}
					ucState=MODEM_STATE_HTTPS_CERT_UPLOAD_DATA;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;

		case MODEM_STATE_HTTPS_CERT_UPLOAD_DATA:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,30000,0,
			(UINT8*)"",
			(UINT8*)"+QFUPL:",(UINT8*)"ERROR",(UINT8*)"",
			0,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : HTTPS cert upload wait",
			(UINT8*)"+QFUPL:",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_DONT_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					writeExtEEPROMChar(MEMORY_LOC_CERT_SOURCE, CERT_SOURCE_UPLOADED_TO_MODEM);
					ucState=MODEM_STATE_HTTPS_CERT_CFG_CACERT;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_HTTPS_CERT_CFG_CACERT:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QSSLCFG=\"cacert\",1,\"cacert.pem\"\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : HTTPS cacert cfg",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_HTTPS_SSL_CFG_CTX;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		// ---- HTTPS SSL configuration (4 states, only when ucUseTLS==1) ----

		case MODEM_STATE_HTTPS_SSL_CFG_CTX:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QHTTPCFG=\"sslctxid\",1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : HTTPS sslctxid",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_HTTPS_SSL_CFG_VER;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_HTTPS_SSL_CFG_VER:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QSSLCFG=\"sslversion\",1,4\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : HTTPS sslversion",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_HTTPS_SSL_CFG_CIPHER;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_HTTPS_SSL_CFG_CIPHER:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QSSLCFG=\"ciphersuite\",1,0xFFFF\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : HTTPS ciphersuite",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_HTTPS_SSL_CFG_SECLEVEL;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_HTTPS_SSL_CFG_SECLEVEL:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QSSLCFG=\"seclevel\",1,1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : HTTPS seclevel",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_DEACTIVATE_CONTEXT;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_MODEM_COMMAND_POST:
		{
			UINT32 ulTempAf;			
			getStrLength(modemSetupSettings.PARA.ucModemSetupSettingsPost,&ulTempAf);
			if(ulTempAf<3) 
			{
				ucState=MODEM_STATE_ACTIVATE_CONTEXT;
				break;
			}
			
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,1000,0,
			modemSetupSettings.PARA.ucModemSetupSettingsPost,
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rMODEM : Modem setup cmd Post",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_ACTIVATE_CONTEXT;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_ACTIVATE_CONTEXT;
					uartModem.uiTimerMs=0;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_ACTIVATE_CONTEXT;
					uartModem.uiTimerMs=0;
				}
			}

		}
		break;
		
		
		case MODEM_STATE_ACTIVATE_CONTEXT:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,15000,0,
			(UINT8*)"AT+QIACT=1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rGPRS4G : START BEARER",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_GET_LOCAL_IP_ADD;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;	
					ucErrorRespCntr++;
				}
				
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;
		
		
		case MODEM_STATE_GET_LOCAL_IP_ADD:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,1000,5000,
			(UINT8*)"AT+QIACT?\r\n",
			(UINT8*)"QIACT",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,(UINT8*)"\rGPRS4G : GET IP",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					if (searchString(uartModem.ucRecvBuffer, UART_MODEM_REC_BUFFER_SIZE, (UINT8*) "QIACT:", 6, &uiLoc) == SUCCESS) 
					{
						delayMs(100); //wait to receive full data
			                       for (uiCntr = 0; uiCntr < 20; uiCntr++)
                        				modem.ucIPAddress[uiCntr] = 0;
						if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
						{
							debugSendStr((UINT8C*)"\r GPRS, IP ADDRESS : ");
							
						}
							
							
				                    for (uiCntr = 0; uiCntr < 20; uiCntr++) 
						    {
				                        modem.ucIPAddress[uiCntr] = uartModem.ucRecvBuffer[uiCntr + uiLoc + 14];
							if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
								{
									debugSendChar(modem.ucIPAddress[uiCntr]);
									
								}
				                    }
					       ucState=MODEM_STATE_SIGNAL_STRENGTH_POST;
			                }
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;
		
		case MODEM_STATE_SIGNAL_STRENGTH_POST:
			modem.ucNetworkStatus=1;
			modem.ucSignalStrength=0;
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,3000,100,
			(UINT8*)"AT+CSQ\r\n",
			(UINT8*)"OK",(UINT8*)"",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rGPRS4G : SIGNAL STR",(UINT8*)"OK",(UINT8*)"",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					if (searchString(uartModem.ucRecvBuffer, UART_MODEM_REC_BUFFER_SIZE, (UINT8*) "+CSQ: ", 6, &uiLoc) == SUCCESS) {
						delayMs(100); //wait to receive full data
			                        modem.ucSignalStrength = 0;
			                        for (uiCntr = 0; uiCntr < 2; uiCntr++) {
			            
			                            modem.ucSignalStrength *= 10;
			                            modem.ucSignalStrength += (uartModem.ucRecvBuffer[uiLoc + 6 + uiCntr] - 0x30);
			                        }
						if(modem.ucSignalStrength>40)
							modem.ucSignalStrength=2;
						if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
						{
							debugSendStr((UINT8C*)"\r GPRS, Signal Strength : ");
							debugSendLong(modem.ucSignalStrength,2);
						}
			                    }
					
					ucState=MODEM_STATE_GET_TIME;
					uartModem.uiTimerMs=0;


				}

				ucState=MODEM_STATE_GET_TIME;


			}
		break;


		case MODEM_STATE_GET_TIME:
		{
			if(system.ucFlagDownloadCert==1)
			{
				ucState=MODEM_STATE_CERT_FTP_CFG_ACCOUNT;
				break;
			}
			if(system.ucFlagRTCSynced==1)
			{
				ucState=MODEM_STATE_GET_TOWER_ID;
				break;
			}

			ucSMCmd=1;
			// "OK" is deliberately NOT registered as a response.
			// EC21 sends "OK\r\n+QNTP: 0,..." in one burst; "OK" appears earlier
			// in the buffer and wins any position-based comparison if registered.
			// Registering only "+QNTP: 0," forces the function to ignore "OK"
			// and keep scanning until the success URC is found.
			ucStatus=processModemCmd(&ucSMCmd,20000,0,
			(UINT8*)"AT+QNTP=1,\"time.google.com\"\r\n",
			(UINT8*)"+QNTP: 0,",   // RESP1: NTP success URC (only registered response)
			(UINT8*)"",             // RESP2: unused
			(UINT8*)"",             // RESP3: unused
			0,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rGPRS : NTP SYNC",
			(UINT8*)"SYNCED",(UINT8*)"",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				displayGPRSRecBufferTillCount();
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					// uiLoc points to start of "+QNTP: 0," — skip 9 chars to reach the time
					getRTCFromNTPString(uartModem.ucRecvBuffer+uiLoc+9);
					system.ucFlagRTCSynced=1;
				}

				ucState=MODEM_STATE_GET_TOWER_ID;
			}
		}
		break;


		case MODEM_STATE_GET_TOWER_ID:
		{
			UINT8 ucStoredTowerId[MEMORY_LOC_TOWER_ID_SIZE];
			if(system.ucFlagConfigDownload==1)
			{
				ucState=MODEM_STATE_SETUP_URL;
				break;
			}
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,100,
			(UINT8*)"AT+QENG=\"servingcell\"\r\n",
			(UINT8*)"+QENG:",(UINT8*)"ERROR",(UINT8*)"",
			2,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rMODEM: GET TOWER ID",(UINT8*)"OK",(UINT8*)"ERR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				UINT8 ucNeedGPS=0;
				ucTowerIdBuf[0]=0x00;

				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					UINT8* pucQ=uartModem.ucRecvBuffer+uiLoc;
					UINT8 ucMCC[8]={0},ucMNC[8]={0},ucCID[12]={0};
					extractCsvField(pucQ,4,ucMCC,sizeof(ucMCC));
					extractCsvField(pucQ,5,ucMNC,sizeof(ucMNC));
					extractCsvField(pucQ,6,ucCID,sizeof(ucCID));
					ucTowerIdBuf[0]=0x00;
					concatStirngsToStr1(ucTowerIdBuf,ucMCC,MEMORY_LOC_TOWER_ID_SIZE);
					concatStirngsToStr1(ucTowerIdBuf,(UINT8*)",",MEMORY_LOC_TOWER_ID_SIZE);
					concatStirngsToStr1(ucTowerIdBuf,ucMNC,MEMORY_LOC_TOWER_ID_SIZE);
					concatStirngsToStr1(ucTowerIdBuf,(UINT8*)",",MEMORY_LOC_TOWER_ID_SIZE);
					concatStirngsToStr1(ucTowerIdBuf,ucCID,MEMORY_LOC_TOWER_ID_SIZE);

					readExtEEPROMArray(MEMORY_LOC_TOWER_ID,ucStoredTowerId,MEMORY_LOC_TOWER_ID_SIZE);
					ucStoredTowerId[MEMORY_LOC_TOWER_ID_SIZE-1]=0x00;

					if(meter.PARA.ucLocationLatitude[0]==0x00)
						ucNeedGPS=1;
					else if(isStringsEqual(ucTowerIdBuf,ucStoredTowerId)!=SUCCESS)
						ucNeedGPS=1;
				}
				else
				{
					if(meter.PARA.ucLocationLatitude[0]==0x00) ucNeedGPS=1;
				}

				/* Persist current tower ID now that the GPS decision is made */
				writeExtEEPROMArray(MEMORY_LOC_TOWER_ID,ucTowerIdBuf,MEMORY_LOC_TOWER_ID_SIZE);

				if(system.ucFlagConfigDownload==1)
					ucState=MODEM_STATE_SETUP_URL;
				else if(ucTranserMode==METER_DATA_TRANSFER_MODE_MQTT)
					ucState=MODEM_STATE_MQTT_CHECK_CONN;
				else if(ucTranserMode==METER_DATA_TRANSFER_MODE_FTP)
					ucState=MODEM_STATE_FTP_SET_USN_PWD;
				else
					ucState=MODEM_STATE_SETUP_URL;
			}
		}
		break;


		case MODEM_STATE_LOCATION_POST:
		{
			UINT32 ulF=0;
			fillBufferWithValue(uartModem.ucTraBuffer,UART_MODEM_TRA_BUFFER_SIZE,0x00);
			uartModem.ucTraBuffer[0]=0x00;
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"REQUEST_TYPE\":\"UPDATE_LOCATION\",",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"IMEI\":\"",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,modem.ucIMEINumber,UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"KEY\":\"",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,meter.PARA.ucMeterKey,UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"LATITUDE\":\"",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,meter.PARA.ucLocationLatitude,UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"LONGITUDE\":\"",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,meter.PARA.ucLocationLongitude,UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"FIX_TIME\":\"",UART_MODEM_TRA_BUFFER_SIZE);
			getStrLength(uartModem.ucTraBuffer,&ulF);
			intToArray(ulLocationFixEpoch,10,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulF]);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"}",UART_MODEM_TRA_BUFFER_SIZE);
			ucState=MODEM_STATE_SETUP_URL;
		}
		break;


		case MODEM_STATE_SETUP_URL:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			modem.ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,
				meter.PARA.ucUseTLS ? (UINT8*)"https://" : (UINT8*)"http://",
				GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucServerAddress,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)":",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucServerPort,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucServerPath,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucServerApplication,GENERAL_PURPOSE_BUFF_SIZE);
			//concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"/",GENERAL_PURPOSE_BUFF_SIZE);
			
			//here
			getStrLength(ucGeneralPurposeBuffer,&ulTempAf);
			getStrLength(ucGeneralPurposeBuffer,&ulTempBf);//POSITION OF LAST CHAR IN TRANSMIT BUFFER
			intToASCIIStr(ulTempAf,4,11,&ucGeneralPurposeBuffer[ulTempBf]);
		
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QHTTPURL=",GENERAL_PURPOSE_BUFF_SIZE);
			getStrLength(ucGeneralPurposeBuffer,&ulTempBf);//POSITION OF LAST CHAR IN TRANSMIT BUFFER
			intToASCIIStr(ulTempAf,4,11,&ucGeneralPurposeBuffer[ulTempBf]);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)",60\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"CONNECT",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rGPRS4G : Conn to server",(UINT8*)"Connected",(UINT8*)"ERROR",
			(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_CONNECT_TO_URL;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}

		}
		break;
		
		case MODEM_STATE_CONNECT_TO_URL:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			modem.ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,
				meter.PARA.ucUseTLS ? (UINT8*)"https://" : (UINT8*)"http://",
				GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucServerAddress,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)":",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucServerPort,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucServerPath,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucServerApplication,GENERAL_PURPOSE_BUFF_SIZE);
			//concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"/",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rGPRS4G : Conn to server",(UINT8*)"Connected",(UINT8*)"ERROR",
			(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_SETUP_POST;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}

		}
		break;
		
		case MODEM_STATE_SETUP_POST:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			modem.ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;

			getStrLength(pucData,&ulTempAf);
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QHTTPPOST=",GENERAL_PURPOSE_BUFF_SIZE);
			getStrLength(ucGeneralPurposeBuffer,&ulTempBf);//POSITION OF LAST CHAR IN TRANSMIT BUFFER
			intToASCIIStr(ulTempAf,4,11,&ucGeneralPurposeBuffer[ulTempBf]);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)",80,80\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"CONNECT",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rGPRS4G : Conn to server",(UINT8*)"Connected",(UINT8*)"ERROR",
			(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				delayMs(100);
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_POST_DATA;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;
		
		case MODEM_STATE_POST_DATA:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			modem.ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
						
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,2000,
			pucData,
			(UINT8*)"QHTTPPOST:",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rGPRS4G : Conn to server",(UINT8*)"Connected",(UINT8*)"ERROR",
			(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				delayMs(100);
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_READ_RESPONSE;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}

		}
		break;
		
		case MODEM_STATE_READ_RESPONSE:
			//ucGPRSDataTranferFlag=1;
			ucSMCmd=1;
			
			ucGeneralPurposeBuffer[0]=0x00;
			ucStatus=processModemCmd(&ucSMCmd,15000,2000,
			(UINT8*)"AT+QHTTPREAD=80\r\n",
			(UINT8*)"###",(UINT8*)"",(UINT8*)"",
			1,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,(UINT8*)"\rGPRS4G : Transmitting data",
			(UINT8*)"Tansfer complete",(UINT8*)"",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				delayMs(100);
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					modem.ucDataTransferSuccess=1;
					modem.ucErrorRespCntr=0;
					ucResetCounterF=0;
					modem.ucTimerNonComm=0;
					ucState=MODEM_STATE_IDLE_CON_CLOSE;//0035
					if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
						displayGPRSRecBufferTillCount();
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					//if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
					//	displayGPRSRecBufferTillCount();
				}
				
				checkBufferForCommands(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,0);
			}
		break;
		
		
		case MODEM_STATE_IDLE_CON_CLOSE:

			if(ucFlagLocationPostInProgress)
			{
				/* Location update POST just finished — rebuild normal data payload
				   and send it immediately without signalling transmitData() */
				ucFlagLocationPostInProgress=0;
				readDataToBeTransmittedFromEeprom(0,0);
				if(system.ucFlagConfigDownload==1)
					ucState=MODEM_STATE_SETUP_URL;
				else if(ucTranserMode==METER_DATA_TRANSFER_MODE_MQTT)
					ucState=MODEM_STATE_MQTT_CHECK_CONN;
				else if(ucTranserMode==METER_DATA_TRANSFER_MODE_FTP)
					ucState=MODEM_STATE_FTP_SET_USN_PWD;
				else
					ucState=MODEM_STATE_SETUP_URL;
			}
			else
			{
				*pucSMSStart=0;
				ucState=MODEM_STATE_SIGNAL_STRENGTH_POST;
			}

		break;
		
		
		//mqtt states
		case MODEM_STATE_MQTT_CHECK_CONN:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			//ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
						
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,100,//flag, timout, timeout after response
			(UINT8*)"AT+QMTCONN?\r\n",						// command	
			(UINT8*)"OK",	//  connected to server and ok		// 1st response
			(UINT8*)"QMTCONN: 0,3",	//  open ok, to connect 		// 2nd response
			(UINT8*)"QMTCONN: 0,1",							// 3nd response
			3,MODEM_RETRY_VALID_RESP_NONE,					// number of retry, retry on valid response
			&uiLoc,									
			(UINT8*)"\rGPRS : Checking connection",				//Cmd descripition, 
			(UINT8*)"Connected all ok",(UINT8*)"Conn Open",(UINT8*)"Not Connected",			// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucErrorRespCntr++;
					ucState = MODEM_STATE_MQTT_CFG_VERSION;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_MQTT_SUB_TOPIC;
					
				}
				if(ucStatus==MODEM_RESPONSE_RESP3)
				{
					ucState=MODEM_STATE_MQTT_CONN_CLOSE;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
				
				//displayGPRSRecBufferTillCount();
				
			}

		}
		break;
		
		
		case MODEM_STATE_MQTT_CFG_VERSION:
		{
			// EC21 defaults to MQTT 3.1; force 3.1.1 (version=4) so the broker
			// doesn't drop the TCP connection instead of sending a CONNACK.
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QMTCFG=\"version\",0,4\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rGPRS : MQTT CFG VERSION 3.1.1",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState = meter.PARA.ucUseTLS ? MODEM_STATE_MQTTS_CERT_CHECK
					                              : MODEM_STATE_MQTT_OPEN_CONN;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;

		case MODEM_STATE_MQTT_OPEN_CONN:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			//ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QMTOPEN=0,\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucMQTTServer,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\",",GENERAL_PURPOSE_BUFF_SIZE);	
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucMQTTPort,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;
			
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,1000,//flag, timout, timeout after response
			ucGeneralPurposeBuffer,						// command	
			(UINT8*)"QMTOPEN: 0,0",	//  connected to server and ok		// 1st response
			(UINT8*)"ERROR",	//  open ok, to connect 		// 2nd response
			(UINT8*)"QMTOPEN: 0,2",							// 3nd response
			3,MODEM_RETRY_VALID_RESP_NONE,					// number of retry, retry on valid response
			&uiLoc,									
			(UINT8*)"\rGPRS : OPENING CONNECTION",				//Cmd descripition, 
			(UINT8*)"OPENED",(UINT8*)"ERROR",(UINT8*)"",			// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_MQTT_CONNECT;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_MQTT_CHECK_CONN;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_RESP3)
				{
					ucState=MODEM_STATE_MQTT_CONN_CLOSE;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
				
				//displayGPRSRecBufferTillCount();
				
			}

		}
		break;
		
		case MODEM_STATE_MQTT_CONNECT:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			//ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QMTCONN=0,\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,modem.ucIMEINumber,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\",\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucMQTTUsername,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\",\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucMQTTPassword,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\"\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;

			ucSMCmd=1;
			// RESP1="QMTCONN: 0," catches ANY modem QMTCONN URC (result 0,1,2).
			// RESP2="ERROR" catches immediate local AT error.
			// RESP3="QMTCONN: 0,0,0" is checked last so it overwrites RESP1 only on success.
			// Timeout=30s: modem default is 5s×4=20s internal CONNACK wait; we must outlast it
			// so the modem finishes before we send QMTCLOSE. Retry=0: one attempt only.
			ucStatus=processModemCmd(&ucSMCmd,30000,1000,//flag, timout, timeout after response
			ucGeneralPurposeBuffer,						// command
			(UINT8*)"QMTCONN: 0,",		// any QMTCONN result (result 0, 1, or 2)	// 1st response
			(UINT8*)"ERROR",		// local modem error				// 2nd response
			(UINT8*)"QMTCONN: 0,0,0",	// broker accepted (wins over RESP1 on success)	// 3rd response
			0,MODEM_RETRY_VALID_RESP_NONE,					// no AT-level retry; modem retries internally
			&uiLoc,
			(UINT8*)"\rGPRS : MQTT CONNECT",				//Cmd descripition,
			(UINT8*)"REFUSED",(UINT8*)"ERROR",(UINT8*)"CONNECTED",		// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP3)
				{
					ucRetryCntr=0;
					ucState=MODEM_STATE_MQTT_SUB_TOPIC;
				}
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucRetryCntr++;
					ucErrorRespCntr++;
					ucState=MODEM_STATE_MQTT_CONN_CLOSE;
					displayGPRSRecBufferTillCount();
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucRetryCntr++;
					ucErrorRespCntr++;
					ucState=MODEM_STATE_MQTT_CONN_CLOSE;
					displayGPRSRecBufferTillCount();
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucRetryCntr++;
					ucState=MODEM_STATE_MQTT_CONN_CLOSE;
					uartModem.uiTimerMs=0;
				}

			}

		}
		break;

		case MODEM_STATE_MQTT_SUB_TOPIC:
		{
			unsigned long ulTempAf=0,ulTempBf=0;
			unsigned long ulLocationF;
			//ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QMTSUB=0,1,\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucMQTTTopicSub,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\",1\r\n",GENERAL_PURPOSE_BUFF_SIZE);	
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,30000,1000,//flag, timout, timeout after response
			ucGeneralPurposeBuffer,						// command	
			(UINT8*)"QMTSUB: 0,1,",	//  connected to server and ok		// 1st response//1_9 -> 0, changed to 0,1
			(UINT8*)"ERROR",	//  open ok, to connect 		// 2nd response
			(UINT8*)"ERROR",							// 3nd response
			3,MODEM_RETRY_VALID_RESP_NONE,					// number of retry, retry on valid response
			&uiLoc,									
			(UINT8*)"\rGPRS : SUB TO TOPIC",				//Cmd descripition, 
			(UINT8*)"SUCCESS",(UINT8*)"ERROR",(UINT8*)"",			// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
					if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_MQTT_PUB_TOPIC_SETUP;	
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_MQTT_CONN_CLOSE;//GO TO QMT CLOSE
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_RESP3)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
				
				//displayGPRSRecBufferTillCount();
				
			}

		}
		break;
		
		case MODEM_STATE_MQTT_PUB_TOPIC_SETUP:
		{
			unsigned long ulTempAf=0,ulTempBf=0;
			
			
			//ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QMTPUB=0,1,1,0,\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucMQTTTopicPub,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\"\r\n",GENERAL_PURPOSE_BUFF_SIZE);	
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,0,//flag, timout, timeout after response
			ucGeneralPurposeBuffer,						// command	
			(UINT8*)">",	//  connected to server and ok		// 1st response
			(UINT8*)"ERROR",	//  open ok, to connect 		// 2nd response
			(UINT8*)"",							// 3nd response
			3,MODEM_RETRY_VALID_RESP_NONE,					// number of retry, retry on valid response
			&uiLoc,									
			(UINT8*)"\rGPRS : SETUP PUB TOPIC",				//Cmd descripition, 
			(UINT8*)"SUCCESS",(UINT8*)"ERROR",(UINT8*)"",			// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_MQTT_PUB_TOPIC_TRANSMIT;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_MQTT_CONN_CLOSE;//GO TO QMT CLOSE
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_RESP3)
				{
					ucState=MODEM_STATE_MQTT_CONN_CLOSE;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_MQTT_CONN_CLOSE;
					uartModem.uiTimerMs=0;
				}
				
				//displayGPRSRecBufferTillCount();
				
			}

		}
		break;
		
		case MODEM_STATE_MQTT_PUB_TOPIC_TRANSMIT:
		{
			unsigned long ulDataLen=0;

			// Append Ctrl+Z so the Quectel modem knows the payload is complete
			getStrLength(pucData,&ulDataLen);
			pucData[ulDataLen]   = 0x1A;
			pucData[ulDataLen+1] = 0x00;

			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,1000,
			pucData,
			(UINT8*)"+QMTPUB: 0,1,0",	// Quectel publish ack: tcpID=0, msgID=1, result=0
			(UINT8*)"ERROR",	//  open ok, to connect 		// 2nd response
			(UINT8*)"",							// 3nd response
			0,MODEM_RETRY_VALID_RESP_NONE,					// number of retry, retry on valid response
			&uiLoc,									
			(UINT8*)"\rGPRS : PUB MESSAGE",				//Cmd descripition, 
			(UINT8*)"SUCCESS",(UINT8*)"ERROR",(UINT8*)"",			// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) )
					displayGPRSRecBufferTillCount();
	
					
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					modem.ucDataTransferSuccess=1;
					modem.ucErrorRespCntr=0;
					ucResetCounterF=0;
					modem.ucTimerNonComm=0;
					ucState=MODEM_STATE_MQTT_POST_PUB_DISC;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_MQTT_POST_PUB_DISC;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_RESP3)
				{
					ucErrorRespCntr++;
					ucState=MODEM_STATE_MQTT_POST_PUB_DISC;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					uartModem.uiTimerMs=0;
					ucState=MODEM_STATE_MQTT_POST_PUB_DISC;
				}
				
				
				
			}

		}
		break;
		
		case MODEM_STATE_MQTT_CONN_CLOSE:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			//ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;

			ucSMCmd=1;
			// RESP1="OK": modem always sends OK synchronously for QMTCLOSE, even if TCP
			// was already closed by the remote. This avoids the previous hang where we waited
			// for "+QMTCLOSE: 0,0" URC which never came when broker closed TCP first.
			// RESP3="QMTCLOSE: 0,": catches the URC if it arrives in the same receive window
			// as OK (both checked in STATE_WAIT_FOR_RESP; RESP3 wins being checked last).
			ucStatus=processModemCmd(&ucSMCmd,8000,500,//flag, timout, timeout after response
			(UINT8*)"AT+QMTCLOSE=0\r\n",						// command
			(UINT8*)"OK",			// synchronous OK (always comes)		// 1st response
			(UINT8*)"ERROR",		// modem rejects (no open connection)		// 2nd response
			(UINT8*)"QMTCLOSE: 0,",	// URC (wins if in buffer with OK)		// 3rd response
			1,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rGPRS : MQTT CONN CLOSE",				//Cmd descripition,
			(UINT8*)"CLOSED",(UINT8*)"ERROR",(UINT8*)"CLOSED",		// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1 || ucStatus==MODEM_RESPONSE_RESP3)
				{
					if(ucRetryCntr >= 3)
					{
						ucRetryCntr=0;
						ucState=MODEM_STATE_MQTT_CONN_IDLE;
					}
					else
					{
						ucState=MODEM_STATE_MQTT_CHECK_CONN;
					}
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucErrorRespCntr++;
					if(ucRetryCntr >= 3)
					{
						ucRetryCntr=0;
						ucState=MODEM_STATE_MQTT_CONN_IDLE;
					}
					else
					{
						ucState=MODEM_STATE_MQTT_CHECK_CONN;
					}
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}

				//displayGPRSRecBufferTillCount();

			}

		}
		break;


		case MODEM_STATE_MQTT_CONN_IDLE:


				*pucSMSStart=0;
				ucState=MODEM_STATE_CHECK_MODEM;

		break;


		case MODEM_STATE_MQTT_POST_PUB_DISC:
		{
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,500,
			(UINT8*)"AT+QMTDISC=0\r\n",
			(UINT8*)"OK",
			(UINT8*)"ERROR",
			(UINT8*)"QMTDISC: 0,",
			0,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rGPRS : MQTT DISC",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"DISC",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				ucState=MODEM_STATE_MQTT_POST_PUB_CLOSE;
			}
		}
		break;


		case MODEM_STATE_MQTT_POST_PUB_CLOSE:
		{
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,8000,500,
			(UINT8*)"AT+QMTCLOSE=0\r\n",
			(UINT8*)"OK",
			(UINT8*)"ERROR",
			(UINT8*)"QMTCLOSE: 0,",
			0,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rGPRS : MQTT CLOSE",
			(UINT8*)"CLOSED",(UINT8*)"ERROR",(UINT8*)"CLOSED",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				ucState=MODEM_STATE_MQTT_CONN_IDLE;
			}
		}
		break;


		// ---- MQTTS certificate check / upload (states 127-130, 139) ----

		case MODEM_STATE_MQTTS_CERT_CHECK:
		{
			/* No AT command needed — CERT_SOURCE fully determines the action.
			   NEW_FILE_RECEIVED: delete old modem cert then upload from EEPROM.
			   UNKNOWN / UPLOADED_TO_MODEM: skip upload, go straight to SSL config. */
			UINT8 ucCertSrc;
			readExtEEPROMChar(MEMORY_LOC_CERT_SOURCE,&ucCertSrc);
			if(ucCertSrc==CERT_SOURCE_NEW_FILE_RECEIVED)
				ucState=MODEM_STATE_MQTTS_CERT_DELETE;
			else
				ucState=MODEM_STATE_MQTTS_CERT_CFG_CACERT;
		}
		break;

		case MODEM_STATE_MQTTS_CERT_DELETE:
		{
			/* Delete any existing cacert.pem from modem UFS.
			   Ignore ERROR (file may not exist) — always proceed to upload. */
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QFDEL=\"cacert.pem\"\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : MQTTS cert QFDEL",
			(UINT8*)"deleted",(UINT8*)"no file",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
				ucState=MODEM_STATE_MQTTS_CERT_UPLOAD_CMD;
		}
		break;

		case MODEM_STATE_MQTTS_CERT_UPLOAD_CMD:
		{
			UINT16 uiCertLen;
			UINT32 ulTempAf;
			UINT16 uiIdx;
			UINT8 ucByte;
			readExtEEPROMInt(MEMORY_LOC_CERT_LEN,&uiCertLen);
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QFUPL=\"cacert.pem\",",GENERAL_PURPOSE_BUFF_SIZE);
			getStrLength(ucGeneralPurposeBuffer,&ulTempAf);
			intToASCIIStr((UINT32)uiCertLen,4,10,&ucGeneralPurposeBuffer[ulTempAf]);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)",30\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"CONNECT",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,(UINT8*)"\rMODEM : MQTTS cert QFUPL",
			(UINT8*)"CONNECT",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					clearGPRSRecBuffer();
					uartModem.uiTimerMs=0;
					for(uiIdx=0; uiIdx<uiCertLen; uiIdx++)
					{
						readExtEEPROMChar((UINT16)(MEMORY_LOC_CERT_DATA+uiIdx),&ucByte);
						GPRSSendChar(ucByte);
					}
					ucState=MODEM_STATE_MQTTS_CERT_UPLOAD_DATA;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;

		case MODEM_STATE_MQTTS_CERT_UPLOAD_DATA:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,30000,0,
			(UINT8*)"",
			(UINT8*)"+QFUPL:",(UINT8*)"ERROR",(UINT8*)"",
			0,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : MQTTS cert upload wait",
			(UINT8*)"+QFUPL:",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_DONT_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					writeExtEEPROMChar(MEMORY_LOC_CERT_SOURCE, CERT_SOURCE_UPLOADED_TO_MODEM);
					ucState=MODEM_STATE_MQTTS_CERT_CFG_CACERT;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_MQTTS_CERT_CFG_CACERT:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QSSLCFG=\"cacert\",1,\"cacert.pem\"\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : MQTTS cacert cfg",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_MQTTS_SSL_CFG_BIND;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		// ---- MQTTS SSL configuration (4 states, only when ucUseTLS==1) ----

		case MODEM_STATE_MQTTS_SSL_CFG_BIND:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QMTSSLCFG=0,1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : MQTTS sslcfg bind",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_MQTTS_SSL_CFG_VER;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_MQTTS_SSL_CFG_VER:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QSSLCFG=\"sslversion\",1,4\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : MQTTS sslversion",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_MQTTS_SSL_CFG_CIPHER;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_MQTTS_SSL_CFG_CIPHER:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QSSLCFG=\"ciphersuite\",1,0xFFFF\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : MQTTS ciphersuite",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_MQTTS_SSL_CFG_SECLEVEL;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_MQTTS_SSL_CFG_SECLEVEL:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,0,
			(UINT8*)"AT+QSSLCFG=\"seclevel\",1,1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			NO_OF_RETRY_3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : MQTTS seclevel",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_MQTT_OPEN_CONN;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;


		case MODEM_STATE_DEACTIVATE_CONTEXT:
		{
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,500,
			(UINT8*)"AT+QIDEACT=1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			1,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rGPRS4G : DEACT CONTEXT",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				ucState=MODEM_STATE_MODEM_COMMAND_POST;
			}
		}
		break;

		case MODEM_STATE_FTP_SET_USN_PWD:
		{
			unsigned long ulTempAf=0,ulTempBf=0;
			//ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QFTPCFG=\"account\",\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucFTPServerUsername,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\",\"",GENERAL_PURPOSE_BUFF_SIZE);	
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucFTPServerPassword,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\"\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,1000,//flag, timout, timeout after response
			ucGeneralPurposeBuffer,						// command	
			(UINT8*)"OK",	//  connected to server and ok		// 1st response
			(UINT8*)"ERROR",	//  open ok, to connect 		// 2nd response
			(UINT8*)"ERROR",							// 3nd response
			3,MODEM_RETRY_VALID_RESP_NONE,					// number of retry, retry on valid response
			&uiLoc,									
			(UINT8*)"\rGPRS : FTP SET USN PWD",				//Cmd descripition, 
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",			// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_FTP_SET_FILE_TYPE;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_RESP3)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
				
				//displayGPRSRecBufferTillCount();
				
			}
		}
		break;
		
		
		case MODEM_STATE_FTP_SET_FILE_TYPE:
		
			ucSMCmd=1;
			
			ucStatus=processModemCmd(&ucSMCmd,10000,1000,//flag, timout, timeout after response
			(UINT8*)"AT+QFTPCFG=\"filetype\",1\r\n",						// command	
			(UINT8*)"OK",	//  connected to server and ok		// 1st response
			(UINT8*)"ERROR",	//  open ok, to connect 		// 2nd response
			(UINT8*)"ERROR",							// 3nd response
			3,MODEM_RETRY_VALID_RESP_NONE,					// number of retry, retry on valid response
			&uiLoc,									
			(UINT8*)"\rGPRS : SET FILE TYPE",				//Cmd descripition, 
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",			// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_FTP_SET_TRANS_MODE;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_RESP3)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
				
				//displayGPRSRecBufferTillCount();
				
			}
			
		break;
		
		case MODEM_STATE_FTP_SET_TRANS_MODE:
		ucSMCmd=1;

			ucStatus=processModemCmd(&ucSMCmd,10000,1000,//flag, timout, timeout after response
			(UINT8*)"AT+QFTPCFG=\"transmode\",1\r\n",						// command
			(UINT8*)"OK",	//  connected to server and ok		// 1st response
			(UINT8*)"ERROR",	//  open ok, to connect 		// 2nd response
			(UINT8*)"ERROR",							// 3nd response
			3,MODEM_RETRY_VALID_RESP_NONE,					// number of retry, retry on valid response
			&uiLoc,
			(UINT8*)"\rGPRS : SET Tranmode",				//Cmd descripition,
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",			// resp 1 desc, resp2 desc, resp3 desc
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_FTP_SET_CONTEXT;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_RESP3)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}

		break;

		case MODEM_STATE_FTP_SET_CONTEXT:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,1000,
			(UINT8*)"AT+QFTPCFG=\"contextid\",1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rGPRS : FTP SET CONTEXT",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_FTP_CONNECT;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;
		
		
		
		
		case MODEM_STATE_FTP_CONNECT:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			modem.ucGPRSConStatus=1;
			
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QFTPOPEN=\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucFTPServerAddress,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\",",GENERAL_PURPOSE_BUFF_SIZE);
			if(pucFTPServerPort[0] != 0x00)
				concatStirngsToStr1(ucGeneralPurposeBuffer,pucFTPServerPort,GENERAL_PURPOSE_BUFF_SIZE);
			else
				concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"21",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,60000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"+QFTPOPEN: 0,0",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rGPRS4G : FTP OPEN",(UINT8*)"Connected",(UINT8*)"ERROR",
			(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_FTP_SET_FILE_PATH;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		
		break;
		
		
		case MODEM_STATE_FTP_SET_FILE_PATH:
		{
			unsigned long ulTempAf=0,ulTempBf=0;;
			modem.ucGPRSConStatus=1;
			
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QFTPCWD=\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucFTPServerPath,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\"\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,30000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"+QFTPCWD: 0,0",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rGPRS4G : FTP CWD",(UINT8*)"OK",(UINT8*)"ERROR",
			(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_FTP_SETUP_TRANSMISSION;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
			
		}
		break;
		
		
		case MODEM_STATE_FTP_SETUP_TRANSMISSION:
		{
			unsigned long ulTempAf=0,ulTempBf=0,ulEpochTime;
			modem.ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QFTPPUT=\"2CHL_",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,meter.PARA.ucMeterSlno,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"_",GENERAL_PURPOSE_BUFF_SIZE);
			ulEpochTime=ucGetEpochTime() + (UINT32)meter.PARA.fUTCOffsetSec;
			getStrLength(ucGeneralPurposeBuffer,&ulTempAf);
			intToASCIIStr(ulEpochTime,10,25,&ucGeneralPurposeBuffer[ulTempAf]);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"000.txt\",\"COM:\",0\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"CONNECT",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,
			(UINT8*)"\rGPRS4G : Conn to server",(UINT8*)"Connected",(UINT8*)"ERROR",
			(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_FTP_TRANSMIT_DATA;				
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;
		
		
		case MODEM_STATE_FTP_TRANSMIT_DATA:
		{
			
		
			unsigned long ulTempAf=0,ulTempBf=0;;
			modem.ucGPRSConStatus=1;
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,pucData,GENERAL_PURPOSE_BUFF_SIZE);
			getStrLength(ucGeneralPurposeBuffer,&ulTempAf);
			if(ulTempAf > GENERAL_PURPOSE_BUFF_SIZE-2)
				ulTempAf = GENERAL_PURPOSE_BUFF_SIZE-2;
			ucGeneralPurposeBuffer[ulTempAf]   = 0x1A;
			ucGeneralPurposeBuffer[ulTempAf+1] = 0x00;
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,60000,2000,
			ucGeneralPurposeBuffer,
			(UINT8*)"+QFTPPUT: 0,",(UINT8*)"ERROR",(UINT8*)"",
			0,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rFTP : transmit data",(UINT8*)"+QFTPPUT: 0,",(UINT8*)"ERROR",
			(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					ucState=MODEM_STATE_FTP_CLOSE;
					modem.ucDataTransferSuccess=1;
					modem.ucErrorRespCntr=0;
					ucResetCounterF=0;
					modem.ucTimerNonComm=0;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					ucErrorRespCntr++;
				}
				if(ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_FTP_CLOSE;
					modem.ucDataTransferSuccess=1;
					modem.ucErrorRespCntr=0;
					ucResetCounterF=0;
					modem.ucTimerNonComm=0;
				}
			}


		}
		break;


		case MODEM_STATE_FTP_CLOSE:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,1000,
			(UINT8*)"AT+QFTPCLOSE\r\n",
			(UINT8*)"+QFTPCLOSE: 0,0",(UINT8*)"ERROR",(UINT8*)"",
			0,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rFTP : close",(UINT8*)"+QFTPCLOSE: 0,0",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				ucState=MODEM_STATE_FTP_IDLE;
			}
		break;

		case MODEM_STATE_FTP_IDLE:
		{
			*pucSMSStart=0;
			ucState=MODEM_STATE_CHECK_MODEM;
		}
		break;
		
		
		
		// ---- FTP certificate download (states 131-137, Method 2) ----

		case MODEM_STATE_CERT_FTP_CFG_ACCOUNT:
		{
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QFTPCFG=\"account\",\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,certFtpConfig.PARA.ucUser,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\",\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,certFtpConfig.PARA.ucPass,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\"\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,1000,
			ucGeneralPurposeBuffer,
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : CERT FTP account",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_CERT_FTP_CFG_FILETYPE;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;

		case MODEM_STATE_CERT_FTP_CFG_FILETYPE:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,1000,
			(UINT8*)"AT+QFTPCFG=\"filetype\",1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : CERT FTP filetype",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_CERT_FTP_CFG_TRANSMODE;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_CERT_FTP_CFG_TRANSMODE:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,1000,
			(UINT8*)"AT+QFTPCFG=\"transmode\",1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : CERT FTP transmode",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_CERT_FTP_CFG_CONTEXTID;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_CERT_FTP_CFG_CONTEXTID:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,5000,1000,
			(UINT8*)"AT+QFTPCFG=\"contextid\",1\r\n",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : CERT FTP contextid",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_CERT_FTP_OPEN;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		break;

		case MODEM_STATE_CERT_FTP_OPEN:
		{
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QFTPOPEN=\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,certFtpConfig.PARA.ucServer,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\",",GENERAL_PURPOSE_BUFF_SIZE);
			if(certFtpConfig.PARA.ucPort[0] != 0x00)
				concatStirngsToStr1(ucGeneralPurposeBuffer,certFtpConfig.PARA.ucPort,GENERAL_PURPOSE_BUFF_SIZE);
			else
				concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"21",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,60000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"+QFTPOPEN: 0,0",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,(UINT8*)"\rMODEM : CERT FTP open",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
					ucState=MODEM_STATE_CERT_FTP_GET;
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;

		case MODEM_STATE_CERT_FTP_GET:
		{
			ucGeneralPurposeBuffer[0]=0x00;
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"AT+QFTPGET=\"",GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,certFtpConfig.PARA.ucPath,GENERAL_PURPOSE_BUFF_SIZE);
			concatStirngsToStr1(ucGeneralPurposeBuffer,(UINT8*)"\",\"UFS:cacert.pem\"\r\n",GENERAL_PURPOSE_BUFF_SIZE);
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,60000,0,
			ucGeneralPurposeBuffer,
			(UINT8*)"+QFTPGET: 0,0",(UINT8*)"ERROR",(UINT8*)"",
			3,MODEM_RETRY_VALID_RESP_2,
			&uiLoc,(UINT8*)"\rMODEM : CERT FTP get",
			(UINT8*)"OK",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
			{
				if(ucStatus==MODEM_RESPONSE_RESP1)
				{
					system.ucFlagDownloadCert=0;
					ucState=MODEM_STATE_CERT_FTP_CLOSE;
				}
				if(ucStatus==MODEM_RESPONSE_RESP2 || ucStatus==MODEM_RESPONSE_TIMEOUT)
				{
					ucState=MODEM_STATE_WAIT_BEFORE_NEXT_RESET;
					uartModem.uiTimerMs=0;
				}
			}
		}
		break;

		case MODEM_STATE_CERT_FTP_CLOSE:
			ucSMCmd=1;
			ucStatus=processModemCmd(&ucSMCmd,10000,1000,
			(UINT8*)"AT+QFTPCLOSE\r\n",
			(UINT8*)"+QFTPCLOSE: 0,0",(UINT8*)"ERROR",(UINT8*)"",
			0,MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,(UINT8*)"\rMODEM : CERT FTP close",
			(UINT8*)"+QFTPCLOSE: 0,0",(UINT8*)"ERROR",(UINT8*)"",
			BUFFER_CLEAR);
			if(ucSMCmd==0)
				ucState=MODEM_STATE_GET_TIME;
		break;

		default:
			ucState = MODEM_STATE_CHECK_MODEM;
		break;
		
		
	}
	modem.ucState=ucState;
	
	
}

UINT8 processModemCmd(
UINT8* pucStatus,
UINT16 uiTimeOut,
UINT16 uiTimoutAfterResp, UINT8* pucCommand, 	UINT8* pucResp1,UINT8* pucResp2,	UINT8* pucResp3,UINT8 ucNoOfRetry,	UINT8 ucRetryOnValidResponse, 	UINT16* uiRespLoc,	UINT8* pucCmdDesc,UINT8* pucResp1Desc,UINT8* pucResp2Desc,UINT8* pucResp3Desc, 	UINT8 ucDontClearBuffer)
{
	#define STATE_SEND_CMD			0
	#define STATE_WAIT_FOR_RESP		1
	#define STATE_WAIT_AFTER_RESP		2
	#define STATE_EXIT			3


	static UINT8 ucState=STATE_SEND_CMD;
	UINT8 ucRespStatus;
	static UINT8 ucResp1Length=0;
	static UINT8 ucResp2Length=0;
	static UINT8 ucResp3Length=0;
	static UINT8 ucRetryAttempt=0;
	UINT32 ulTemp;
	static UINT8 ucReturnValue=0;
	static UINT16 uiRepLocF;

	if(ucPMCResetPending)
	{
		ucPMCResetPending  = 0;
		ucState            = STATE_SEND_CMD;
		ucRetryAttempt     = 0;
		ucReturnValue      = 0;
	}

	if(*pucStatus==0)
	{
		ucRetryAttempt=0;
		return SUCCESS;

	}
	switch (ucState)
	{
		case STATE_SEND_CMD:
		
			getStrLength(pucResp1,&ulTemp);
			ucResp1Length=(unsigned char)ulTemp;
			
			getStrLength(pucResp2,&ulTemp);
			ucResp2Length=(unsigned char)ulTemp;
			
			getStrLength(pucResp3,&ulTemp);
			ucResp3Length=(unsigned char)ulTemp;
			
			if(ucDontClearBuffer==BUFFER_CLEAR)
				clearGPRSRecBuffer();
			
			GPRSSendStr(pucCommand);
			uartModem.uiTimerMs=0;
			ucState=STATE_WAIT_FOR_RESP;
			

			if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) ) 
			{
				debugSendStr((UINT8C*)"\rModem-> cmd : ");
				debugSendStr(pucCommand);
			}
			
			
		break;
		
		
		case STATE_WAIT_FOR_RESP:
			
			if(uartModem.uiTimerMs>uiTimeOut)
			{
				ucState=STATE_SEND_CMD;
				
				if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) ) 
				{
					debugSendStr(pucCmdDesc);
					debugSendStr((UINT8C*)" -> Timeout");
					//displayGPRSRecBufferTillCount();
				}	
				if(ucRetryAttempt<ucNoOfRetry)
				{
					ucRetryAttempt++;
					
				}
				else
				{
					
					ucState=STATE_WAIT_AFTER_RESP;
					ucReturnValue=MODEM_RESPONSE_TIMEOUT;//return MODEM_RESPONSE_RESP1;
					uartModem.uiTimerMs=0;
					
				}
			}
		
			if (ucResp1Length>0)
			{
				if(searchString(uartModem.ucRecvBuffer, UART_MODEM_REC_BUFFER_SIZE,pucResp1,ucResp1Length, &uiRepLocF) == SUCCESS) 
				{

					ucState=STATE_WAIT_AFTER_RESP;
					ucReturnValue=MODEM_RESPONSE_RESP1;//return MODEM_RESPONSE_RESP1;
					uartModem.uiTimerMs=0;
					
					if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) ) 
					{
						//GPRSSendStr((UINT8*)"\r\nResp 1 modem rec buffer");
						//displayGPRSRecBufferTillCount();
					}
				}
				
			}
			
			if (ucResp2Length>0)
			{
				if(searchString(uartModem.ucRecvBuffer, UART_MODEM_REC_BUFFER_SIZE,pucResp2,ucResp2Length, &uiRepLocF) == SUCCESS) 
				{

					ucState=STATE_WAIT_AFTER_RESP;
					ucReturnValue=MODEM_RESPONSE_RESP2;//return MODEM_RESPONSE_RESP2;
					uartModem.uiTimerMs=0;
					
					if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) ) 
					{
						//GPRSSendStr((UINT8*)"\r\nResp 1 modem rec buffer");
						//displayGPRSRecBufferTillCount();
					}
				}
				
			}
			
			if (ucResp3Length>0)
			{
				if(searchString(uartModem.ucRecvBuffer, UART_MODEM_REC_BUFFER_SIZE,pucResp3,ucResp3Length, &uiRepLocF) == SUCCESS) 
				{
					ucState=STATE_WAIT_AFTER_RESP;
					ucReturnValue=MODEM_RESPONSE_RESP3;//return MODEM_RESPONSE_RESP3;
					uartModem.uiTimerMs=0;
					
					if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) ) 
					{
						//GPRSSendStr((UINT8*)"\r\nResp 1 modem rec buffer");
						//displayGPRSRecBufferTillCount();
					}
				
				}
				
			}
			
			
			
		break;
		
		case STATE_WAIT_AFTER_RESP:
		
			
			if(uartModem.uiTimerMs>uiTimoutAfterResp)
			{
				*pucStatus=0;
				*uiRespLoc=uiRepLocF;
				
				if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) ) 
				{
					//GPRSSendStr((UINT8*)"\r\nResp 1 modem rec buffer");
					//displayGPRSRecBufferTillCount();
				}
				
				ucState=STATE_SEND_CMD;
			
				if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) ) 
				{
					debugSendStr(pucCmdDesc);
					debugSendStr((UINT8C*)" -> ");
					
					if(ucReturnValue==MODEM_RESPONSE_RESP1)
					{
						debugSendStr(pucResp1);
					}
					if(ucReturnValue==MODEM_RESPONSE_RESP2)
					{

						debugSendStr(pucResp2);
					}
					if(ucReturnValue==MODEM_RESPONSE_RESP3)
					{

						debugSendStr(pucResp3);
					}
				}
			
				//check to see if retry has to happen in case of valid reponse
				if( (ucRetryOnValidResponse==MODEM_RETRY_VALID_RESP_2) && (ucReturnValue==MODEM_RESPONSE_RESP2) )
				{
					if(ucRetryAttempt<ucNoOfRetry)
					{
						ucRetryAttempt++;
						return MODEM_RESPONSE_NULL;
					}
					else
					{
						*pucStatus=0;
						ucRetryAttempt=0;
						ucState=STATE_SEND_CMD;
						//ucReturnValue=STATE_WAIT_AFTER_RESP;//
						return MODEM_RESPONSE_TIMEOUT;
					}
				}
				else
				{
					ucRetryAttempt=0;
					return ucReturnValue;
				}
			}
		
		break;
		
		default:
			ucState=STATE_SEND_CMD;
		break;
		
		
		
	}
	
	return MODEM_RESPONSE_NULL;
}

void sendSMSAlert(void)
{
	static UINT8 ucSMSState = MODEM_STATE_SMS_RESET;
	static UINT8 ucCmd = 0;
	static UINT8 ucSMSRetry = 0;
	static UINT8 ucSMSNumberIndex = 0;
	UINT8 ucStatus;
	UINT16 uiLoc;
	UINT8 ucSMSCmd[100];
	UINT32 ulLen;

	/* Reject obviously-invalid numbers before touching the modem.
	   A valid number starts with '+' (international) or a digit. */
	if(meter.PARA.ucAlertMobileNumber[0] != '+' &&
	   (meter.PARA.ucAlertMobileNumber[0] < '0' || meter.PARA.ucAlertMobileNumber[0] > '9'))
	{
		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
			debugSendStr((UINT8*)"\rSMS skip: no valid number");
		system.ucFlagSendSMSAlert = 0;
		return;
	}

	if(system.ucFlagPowerONModem == 0)
		startUARTModem();

	switch(ucSMSState)
	{
		case MODEM_STATE_SMS_RESET:
			ucSMSNumberIndex = 0;
			debugSendStr((UINT8C*)"\rSMS : resetModem");
			if(resetModem() == SUCCESS)
			{
				uartModem.uiTimerMs = 0;
				ucPMCResetPending   = 1;
				ucSMSRetry = 0;
				ucSMSState = MODEM_STATE_SMS_CHECK_REG;
			}
		break;

		case MODEM_STATE_SMS_CHECK_REG:
			ucCmd = 1;
			ucStatus = processModemCmd(&ucCmd, 3000, 200,
				(UINT8*)"AT+CREG?\r\n",
				(UINT8*)",1", (UINT8*)",5", (UINT8*)"",
				NO_OF_RETRY_1, MODEM_RETRY_VALID_RESP_NONE,
				&uiLoc, (UINT8*)"\rSMS : net reg",
				(UINT8*)"reg home", (UINT8*)"reg roam", (UINT8*)"", BUFFER_CLEAR);
			if(ucCmd == 0)
			{
				if(ucStatus == MODEM_RESPONSE_RESP1 || ucStatus == MODEM_RESPONSE_RESP2)
				{
					ucSMSRetry = 0;
					ucSMSState = MODEM_STATE_SMS_ENABLE_ERR;
				}
				else
				{
					ucSMSRetry++;
					if(ucSMSRetry >= 30)
					{
						ucSMSRetry = 0;
						ucSMSState = MODEM_STATE_SMS_RESET;
						system.ucFlagSendSMSAlert = 0;
					}
				}
			}
		break;

		case MODEM_STATE_SMS_ENABLE_ERR:
			ucCmd = 1;
			ucStatus = processModemCmd(&ucCmd, 3000, 200,
				(UINT8*)"AT+CMEE=1\r\n",
				(UINT8*)"OK", (UINT8*)"", (UINT8*)"",
				NO_OF_RETRY_1, MODEM_RETRY_VALID_RESP_NONE,
				&uiLoc, (UINT8*)"\rSMS : cmee",
				(UINT8*)"OK", (UINT8*)"", (UINT8*)"", BUFFER_CLEAR);
			if(ucCmd == 0)
			{
				ucSMSState = MODEM_STATE_SMS_SET_TEXT_MODE;
			}
		break;

		case MODEM_STATE_SMS_SET_TEXT_MODE:
			ucCmd = 1;
			ucStatus = processModemCmd(&ucCmd, 3000, 200,
				(UINT8*)"AT+CMGF=1\r\n",
				(UINT8*)"OK", (UINT8*)"", (UINT8*)"",
				NO_OF_RETRY_3, MODEM_RETRY_VALID_RESP_NONE,
				&uiLoc, (UINT8*)"\rSMS : text mode",
				(UINT8*)"OK", (UINT8*)"", (UINT8*)"", BUFFER_CLEAR);
			if(ucCmd == 0)
			{
				if(ucStatus == MODEM_RESPONSE_RESP1)
				{
					ucSMSRetry = 0;
					ucSMSState = MODEM_STATE_SMS_SEND_NUMBER;
				}
				else
				{
					ucSMSRetry++;
					if(ucSMSRetry >= 3)
					{
						ucSMSRetry = 0;
						ucSMSState = MODEM_STATE_SMS_RESET;
						system.ucFlagSendSMSAlert = 0;
					}
				}
			}
		break;

		case MODEM_STATE_SMS_SEND_NUMBER:
		{
			UINT8* pNum;
			if(ucSMSNumberIndex == 1)      pNum = ucAlertMobileNumber2;
			else if(ucSMSNumberIndex == 2) pNum = ucAlertMobileNumber3;
			else                           pNum = meter.PARA.ucAlertMobileNumber;
			ucSMSCmd[0] = 0x00;
			concatStirngsToStr1(ucSMSCmd, (UINT8*)"AT+CMGS=\"", 97);
			concatStirngsToStr1(ucSMSCmd, pNum, 97);
			concatStirngsToStr1(ucSMSCmd, (UINT8*)"\"\r\n", 97);
			ucCmd = 1;
			ucStatus = processModemCmd(&ucCmd, 5000, 200,
				ucSMSCmd,
				(UINT8*)">", (UINT8*)"ERROR", (UINT8*)"",
				NO_OF_RETRY_3, MODEM_RETRY_VALID_RESP_NONE,
				&uiLoc, (UINT8*)"\rSMS : set number",
				(UINT8*)">", (UINT8*)"ERROR", (UINT8*)"", BUFFER_CLEAR);
			if(ucCmd == 0)
			{
				if(ucStatus == MODEM_RESPONSE_RESP1)
					ucSMSState = MODEM_STATE_SMS_SEND_TEXT;
				else
					ucSMSState = MODEM_STATE_SMS_RESET;
			}
		}
		break;

		case MODEM_STATE_SMS_SEND_TEXT:
		{
			UINT8 ucValStr[12];
			UINT8 ucPDig;
			UINT8 ucChID;
			ucSMSCmd[0] = 0x00;
			if(system.ucSMSSimulated)
			{
				concatStirngsToStr1(ucSMSCmd, (UINT8*)"TEST: ", 97);
				concatStirngsToStr1(ucSMSCmd, meter.PARA.ucMeterSlno, 97);
				concatStirngsToStr1(ucSMSCmd, (UINT8*)" Ch:1 Pressure:", 97);
				ucValStr[0] = 0x00;
				formatAlarmValue(system.fSMSAlarmValue, ucValStr, 12);
				concatStirngsToStr1(ucSMSCmd, ucValStr, 97);
				concatStirngsToStr1(ucSMSCmd, (UINT8*)" Pulse:", 97);
				ucValStr[0] = 0x00;
				ucPDig = getNoOfDigits(system.ulPulseCounter);
				if(ucPDig == 0) ucPDig = 1;
				intToASCIIStr(system.ulPulseCounter, ucPDig, 12, ucValStr);
				concatStirngsToStr1(ucSMSCmd, ucValStr, 97);
			}
			else
			{
				ucChID = alarmConfig[system.ucSMSAlarmIndex].PARA.ucChannelID;
				concatStirngsToStr1(ucSMSCmd, (UINT8*)"ALERT: ", 97);
				concatStirngsToStr1(ucSMSCmd, meter.PARA.ucMeterSlno, 97);
				concatStirngsToStr1(ucSMSCmd, (UINT8*)" Ch:", 97);
				ucValStr[0] = 0x00;
				intToASCIIStr((UINT32)ucChID, 1, 12, ucValStr);
				concatStirngsToStr1(ucSMSCmd, ucValStr, 97);
				concatStirngsToStr1(ucSMSCmd, (UINT8*)" ", 97);
				concatStirngsToStr1(ucSMSCmd, channelConfig[ucChID - 1].PARA.ucSensor, 97);
				concatStirngsToStr1(ucSMSCmd, (UINT8*)" ", 97);
				concatStirngsToStr1(ucSMSCmd, alarmConfig[system.ucSMSAlarmIndex].PARA.ucType, 97);
				concatStirngsToStr1(ucSMSCmd, (UINT8*)": ", 97);
				ucValStr[0] = 0x00;
				formatAlarmValue(system.fSMSAlarmValue, ucValStr, 12);
				concatStirngsToStr1(ucSMSCmd, ucValStr, 97);
				if(system.ucSMSAlarmSuffix==1)
					concatStirngsToStr1(ucSMSCmd, (UINT8*)" continues", 97);
				else if(system.ucSMSAlarmSuffix==2)
					concatStirngsToStr1(ucSMSCmd, (UINT8*)" cleared", 97);
			}
			concatStirngsToStr1(ucSMSCmd, (UINT8*)" ", 97);
			ucValStr[0] = 0x00;
			intToASCIIStr((UINT32)sRTC.ucDate,    2, 12, ucValStr);
			concatStirngsToStr1(ucSMSCmd, ucValStr, 97);
			concatStirngsToStr1(ucSMSCmd, (UINT8*)"/", 97);
			ucValStr[0] = 0x00;
			intToASCIIStr((UINT32)sRTC.ucMonth,   2, 12, ucValStr);
			concatStirngsToStr1(ucSMSCmd, ucValStr, 97);
			concatStirngsToStr1(ucSMSCmd, (UINT8*)"/", 97);
			ucValStr[0] = 0x00;
			intToASCIIStr((UINT32)sRTC.ucYear,    2, 12, ucValStr);
			concatStirngsToStr1(ucSMSCmd, ucValStr, 97);
			concatStirngsToStr1(ucSMSCmd, (UINT8*)" ", 97);
			ucValStr[0] = 0x00;
			intToASCIIStr((UINT32)sRTC.ucHours,   2, 12, ucValStr);
			concatStirngsToStr1(ucSMSCmd, ucValStr, 97);
			concatStirngsToStr1(ucSMSCmd, (UINT8*)":", 97);
			ucValStr[0] = 0x00;
			intToASCIIStr((UINT32)sRTC.ucMinutes, 2, 12, ucValStr);
			concatStirngsToStr1(ucSMSCmd, ucValStr, 97);
			getStrLength(ucSMSCmd, &ulLen);
			if(ulLen < 97)
				ucSMSCmd[ulLen] = 0x1A;
			ucSMSCmd[ulLen + 1] = 0x00;
			ucCmd = 1;
			ucStatus = processModemCmd(&ucCmd, 15000, 500,
				ucSMSCmd,
				(UINT8*)"+CMGS:", (UINT8*)"ERROR", (UINT8*)"",
				NO_OF_RETRY_1, MODEM_RETRY_VALID_RESP_NONE,
				&uiLoc, (UINT8*)"\rSMS : send text",
				(UINT8*)"+CMGS:", (UINT8*)"ERROR", (UINT8*)"", BUFFER_CLEAR);
			if(ucCmd == 0)
			{
				if(ucStatus != MODEM_RESPONSE_RESP1)
					displayGPRSRecBufferTillCount();
				ucSMSNumberIndex++;
				{
					UINT8* pNext = (ucSMSNumberIndex == 1) ? ucAlertMobileNumber2 : ucAlertMobileNumber3;
					if(ucSMSNumberIndex < 3 &&
					   (pNext[0] == '+' || (pNext[0] >= '0' && pNext[0] <= '9')))
					{
						ucSMSState = MODEM_STATE_SMS_SEND_NUMBER;
					}
					else
					{
						ucSMSNumberIndex = 0;
						ucSMSState = MODEM_STATE_SMS_RESET;
						system.ucFlagSendSMSAlert = 0;
						system.ucSMSSimulated = 0;
					}
				}
			}
		}
		break;

		default:
			ucSMSState = MODEM_STATE_SMS_RESET;
		break;
	}
}

UINT8 resetModem(void)
{
	UINT8 ucI;
	/* Blocking PWRKEY sequence — completes in one call so both callers
	   (gprsTranferDataToServer4G and sendSMSAlert) get an independent,
	   uninterrupted reset without sharing static timer state. */
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
		debugSendStr((UINT8*)"\rGRPS-> Rst mdm 0");
	MODEM_PWR_KEY=0;
	for(ucI=0; ucI<3; ucI++) { R_WDT_Restart(); delayMs(1000); }

	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
		debugSendStr((UINT8*)"\rGRPS-> Rst mdm 1");
	MODEM_PWR_KEY=1;
	for(ucI=0; ucI<11; ucI++) { R_WDT_Restart(); delayMs(1000); }

	return SUCCESS;
}
UINT8 GPRSSendChar(UINT8 ucData)
{
	
	UARTSendChar(UART_PORT_MODEM,ucData);
	return SUCCESS;
}
UINT8 GPRSSendStr(UINT8C *ucStr)
{
	unsigned char ucTraData=0;
	ucTraData=*ucStr;
	while(*ucStr)
	{
		UARTSendChar(UART_PORT_MODEM,*ucStr++);
	}
	return SUCCESS;
}
UINT8 clearGPRSRecBuffer(void)
{
	UINT16 ucCntr=0;
	for(ucCntr=0;ucCntr<UART_MODEM_REC_BUFFER_SIZE;ucCntr++)
		uartModem.ucRecvBuffer[ucCntr]=0x00;
		
	uartModem.uiReceiveCount=0;	
	return SUCCESS;
}
UINT8 displayGPRSRecBuffer(void)
{
	UINT16 ucCntr=0;
	if( (flagsDebug.ucDebugMode!=DEBUG_MODE_ALL) && (flagsDebug.ucDebugMode!=DEBUG_MODE_NETWORK) )
		return SUCCESS;
	debugSendStr((UINT8*)"\rGPRS recBuff :");
	for(ucCntr=0;ucCntr<UART_MODEM_REC_BUFFER_SIZE;ucCntr++)
		debugSendChar(uartModem.ucRecvBuffer[ucCntr]);

	return SUCCESS;
}
UINT8 displayGPRSRecBufferTillCount(void)
{
	UINT16 ucCntr=0;
	if( (flagsDebug.ucDebugMode!=DEBUG_MODE_ALL) && (flagsDebug.ucDebugMode!=DEBUG_MODE_NETWORK) )
		return SUCCESS;
	debugSendStr((UINT8*)"\rGPRS recBuffCount :");
	debugSendLong(uartModem.uiReceiveCount,4);
	debugSendStr((UINT8*)", message :");
	for(ucCntr=0;ucCntr<uartModem.uiReceiveCount;ucCntr++)
		debugSendChar(uartModem.ucRecvBuffer[ucCntr]);

	return SUCCESS;
}

/*
 * fetchAndSaveIMEI() — called once at startup (from main, before entering the
 * main loop).  If modem.ucIMEINumber already holds a valid 15-digit IMEI (loaded
 * from EEPROM by readStoredConfigs), it returns immediately.  Otherwise it polls
 * the modem with AT (up to 5 × 1 s) and then AT+GSN, validates the 15-digit
 * result, writes it to EEPROM, and updates modem.ucIMEINumber.  This ensures the
 * real IMEI is available via BT even in NOT_INSTALLED mode where the regular modem
 * session never runs.
 */
void fetchAndSaveIMEI(void)
{
	UINT8 ucSMCmd;
	UINT8 ucStatus;
	UINT16 uiLoc;
	UINT8 ucCntr;
	UINT8 ucRetry;

	/* Check that all 15 positions hold ASCII digits — the boot default
	   "0123456789" fails this because positions 10-14 are null. */
	ucCntr = 0;
	while(ucCntr < 15 &&
	      modem.ucIMEINumber[ucCntr] >= '0' &&
	      modem.ucIMEINumber[ucCntr] <= '9')
		ucCntr++;
	if(ucCntr == 15)
	{
		debugSendStr((UINT8C*)"\r\nIMEI: EEPROM valid, skip modem query");
		return;
	}

	debugSendStr((UINT8C*)"\r\nIMEI: querying modem...");

	/* Poll AT until modem is ready (up to 5 attempts × 1 s each). */
	ucStatus = MODEM_RESPONSE_NULL;
	for(ucRetry = 0; ucRetry < 5; ucRetry++)
	{
		ucSMCmd = 1;
		do {
			R_WDT_Restart();
			ucStatus = processModemCmd(&ucSMCmd, 1000, 0,
				(UINT8*)"AT\r\n",
				(UINT8*)"OK", (UINT8*)"", (UINT8*)"",
				NO_OF_RETRY_1, MODEM_RETRY_VALID_RESP_NONE,
				&uiLoc,
				(UINT8*)"\rIMEI:AT", (UINT8*)"OK", (UINT8*)"", (UINT8*)"",
				BUFFER_CLEAR);
		} while(ucSMCmd != 0);

		if(ucStatus == MODEM_RESPONSE_RESP1)
			break;
	}

	if(ucStatus != MODEM_RESPONSE_RESP1)
	{
		debugSendStr((UINT8C*)"\r\nIMEI: modem not ready");
		return;
	}

	/* Query IMEI. */
	ucSMCmd = 1;
	do {
		R_WDT_Restart();
		ucStatus = processModemCmd(&ucSMCmd, 1000, 100,
			(UINT8*)"AT+GSN\r\n",
			(UINT8*)"OK", (UINT8*)"", (UINT8*)"",
			NO_OF_RETRY_3, MODEM_RETRY_VALID_RESP_NONE,
			&uiLoc,
			(UINT8*)"\rIMEI:AT+GSN", (UINT8*)"OK", (UINT8*)"", (UINT8*)"",
			BUFFER_CLEAR);
	} while(ucSMCmd != 0);

	if(ucStatus != MODEM_RESPONSE_RESP1 || uiLoc < 19)
	{
		debugSendStr((UINT8C*)"\r\nIMEI: AT+GSN failed");
		return;
	}

	/* Extract 15-digit IMEI from receive buffer (same offset as MODEM_STATE_GET_IMIE). */
	for(ucCntr = 0; ucCntr < 15; ucCntr++)
		modem.ucIMEINumber[ucCntr] = uartModem.ucRecvBuffer[uiLoc - 19 + ucCntr];
	modem.ucIMEINumber[15] = 0x00;

	/* Validate all 15 characters before committing to EEPROM. */
	ucCntr = 0;
	while(ucCntr < 15 &&
	      modem.ucIMEINumber[ucCntr] >= '0' &&
	      modem.ucIMEINumber[ucCntr] <= '9')
		ucCntr++;
	if(ucCntr < 15)
	{
		debugSendStr((UINT8C*)"\r\nIMEI: invalid digits, discarding");
		copyString(modem.ucIMEINumber, 19, (UINT8*)"0123456789");
		return;
	}

	writeExtEEPROMArray(MEMORY_LOC_IMEI, modem.ucIMEINumber, MEMORY_LOC_IMEI_SIZE);
	debugSendStr((UINT8C*)"\r\nIMEI saved: ");
	debugSendStr(modem.ucIMEINumber);
}



