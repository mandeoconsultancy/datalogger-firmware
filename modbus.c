#include "modbus.h"
#include "generalFunctions.h"
#include "uart.h"
#include "logger.h"
#include "lowPower.h"
#include "iomap.h"


UINT8 processRS485Packet(UINT8* pucPCF, 
UINT8 ucMeterType, 
UINT8 ucDataType, 
UINT8 ucBaudF, 
UINT8 ucDataBitsF,
UINT8 ucParity,
UINT8 ucStopBits,
UINT16 uiTimeout,
UINT8 ucDeviceAddress,
UINT8 ucFunctionCode,
UINT16 ucRegisterAddress, 
UINT8* pucRespStatus, 
F32* fVal,
UINT8 ucNoOfRetries) {
	#define STATE_CHECK_IDLE_BUS		0
	#define STATE_WAIT_FOR_IDLE		1
	#define STATE_WAIT_ZIGBEE_PACKET	2
	#define STATE_PREPARE_PACKET 		3
	#define STATE_GET_RESPONSE 		4
	#define STATE_PROCESS_REC_PACKET 	5
		
	
    UINT8 ucCntrF = 0;
    UINT8 ucTempF = 0;
    static UINT8 ucRS485Dataype, ucRS485Packet[15];
    static UINT8 ucStateF = STATE_CHECK_IDLE_BUS;
    static F32 fFinalValue;
    static UINT8 ucFinalStatusFlag = RS485_RESP_STAT_NOP;
    static UINT8 ucRespLength;
    static UINT8 ucNoOfAttempts = 0;
    UINT32 ulTemp=0;
    UINT8 ucTraPktTemp[30];
    UINT8 modbusPktString[30];
    
    
    
    if(system.ucFlagPowerONRS485==0)
    	startUARTRS485();
     
    if (*pucPCF == 0) {
        ucStateF = STATE_CHECK_IDLE_BUS;
        ucNoOfAttempts = 0;
	uartRS485.uiTimerMs=0;
        return SUCCESS;
    }

    switch (ucStateF) {
	    
        case STATE_CHECK_IDLE_BUS:
        {
            ucUartInit(UART_PORT_RS485, ucBaudF, ucDataBitsF, ucParity, ucStopBits);
            uartRS485.ucReceiveCount = 2;
            ucStateF = STATE_WAIT_FOR_IDLE;
            uartRS485.uiTimerMs = 0;
        }
        break;

        case STATE_WAIT_FOR_IDLE:
        {
	    
            if (uartRS485.uiTimerMs < 100)
                break;
            if (uartRS485.ucReceiveCount != 2)
                ucStateF = STATE_CHECK_IDLE_BUS;
            else
	    {
		uartRS485.uiTimerMs=0;
		ucStateF = STATE_PREPARE_PACKET;
	    }
        }
            break;
	    //1002
	case STATE_WAIT_ZIGBEE_PACKET:
	{
		if (uartRS485.uiTimerMs < uiTimeout)
                	break;
		ucStateF = STATE_PREPARE_PACKET;
	}
	break;
	
        case STATE_PREPARE_PACKET:
        {
            ucRS485Dataype = ucDataType;

	    ucTempF=1;
	    if( (ucDataType==RS485_DATATYPE_UINT32) || (ucDataType==RS485_DATATYPE_INT32) || (ucDataType==RS485_DATATYPE_F32) )
	   	 ucTempF=2;
	    if( ucDataType==RS485_DATATYPE_F64 )
	   	 ucTempF=4;
		 
	    makeMODUSPacket(ucDeviceAddress,ucFunctionCode,ucRegisterAddress,ucTempF,modbusPktString);
	    
	  
	    
	    ucTraPktTemp[(ucCntrF*2)+0]=0x00;	
	     ucTraPktTemp[(ucCntrF*2)+1]=0x00;
	    
            
		if (ucRS485Dataype == RS485_DATATYPE_INT8)
		    ucRespLength = 6;
		else if (ucRS485Dataype == RS485_DATATYPE_UINT8)
		    ucRespLength = 6;
		else if (ucRS485Dataype == RS485_DATATYPE_UINT16)
		    ucRespLength = 7;
		else if (ucRS485Dataype == RS485_DATATYPE_INT16)
		    ucRespLength = 7;
		else if (ucRS485Dataype == RS485_DATATYPE_COIL_RESP)
		    ucRespLength = 8;
		else if (ucRS485Dataype == RS485_DATATYPE_F64)
		    ucRespLength = 13;
		else
		    ucRespLength = 9;
            
	    


                
		clearModusRecBuff();
		uartRS485.ucReceiveCount = 0;
		
		    for (ucCntrF = 0; ucCntrF < 8; ucCntrF++) 
		    {
	                   ucRS485Packet[ucCntrF] = hexToDecimal(modbusPktString[(ucCntrF*2)+0]) << 4;
	                   ucRS485Packet[ucCntrF] = ucRS485Packet[ucCntrF] | (hexToDecimal(modbusPktString[(ucCntrF*2)+1]));
	            }
		
		
		RS485DE_PIN_STATUS=RS485DE_ENABLE;
		RS485RE_PIN_STATUS=RS485RE_DISABLE;
		for (ucCntrF = 0; ucCntrF < 8; ucCntrF++) 
		{
		    UARTSendChar(UART_PORT_RS485,ucRS485Packet[ucCntrF]);
		}
		RS485DE_PIN_STATUS=RS485DE_DISABLE;
		RS485RE_PIN_STATUS=RS485RE_ENABLE;

		uartRS485.ucFlagWaitForStartPacket=ucRS485Packet[0];//V30_2
		
           

            clearModusRecBuff();
            uartRS485.ucReceiveCount = 0;
            uartRS485.uiTimerMs = 0;
            ucStateF = STATE_GET_RESPONSE;
            fFinalValue = 0;
            ucFinalStatusFlag = 0;
        }
            break;

        case STATE_GET_RESPONSE:
        {
            //if (uartRS485.ucReceiveCount == ucRespLength)
	    //1014
	    if (uartRS485.ucReceiveCount >= ucRespLength)
	    {
              //  ClrWdt();
            } 
	      else if (uartRS485.uiTimerMs < uiTimeout) {
                return FAILURE;
            }

            if (uartRS485.uiTimerMs >= uiTimeout) 
	    {
		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
		{
		
			
	                    displayModusRecBuff();
	          
		}
                if (uartRS485.ucReceiveCount == 0)
                    ucFinalStatusFlag = RS485_RESP_STAT_TIMEOUT;
                else if (uartRS485.ucReceiveCount < ucRespLength)
                    ucFinalStatusFlag = RS485_RESP_STAT_ERR_EXCP;
                else
                    ucFinalStatusFlag = RS485_RESP_STAT_ERR;

                ucStateF = STATE_PROCESS_REC_PACKET;

                return FAILURE;
            } else {
                UINT8 ucCRCStatus;
                


		    if(uartRS485.ucReceiveCount>ucRespLength)
		    {
			if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
			{
				debugSendStr((UINT8*) "\r RS485 Resp err, length mismatch");
			}
			uartRS485.ucReceiveCount=ucRespLength;
		    }

                    ucCRCStatus = checkCRC16(uartRS485.ucRecvBuffer, (UINT8)(uartRS485.ucReceiveCount - 2));
                    if (ucCRCStatus == FAILURE) 
		    {
			if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
			{
	                        displayModusRecBuff();
	                        debugSendStr( (UINT8*) "\r RS485 Resp Received, CRC error ");
	                       
			}
                        ucFinalStatusFlag = RS485_RESP_STAT_ERR_CRC;
                     
                    } 
			else 
		    {
                     
                        ucFinalStatusFlag = RS485_RESP_STAT_OK;
                    }
		    
		    
		    fFinalValue = getDataFromModbusPAcket(ucRS485Dataype,ucMeterType, &uartRS485.ucRecvBuffer[3]);
		    
		    
		
		    
                    
                
		
            }
            ucStateF = STATE_PROCESS_REC_PACKET;
        }
            break;

        case STATE_PROCESS_REC_PACKET:
        {

            if (ucFinalStatusFlag != 1) 
	    {
		    
		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
		{
	                debugSendStr((UINT8*) "\r RS485 No Of attempts ");
	                debugSendLong( ucNoOfAttempts, 2);
		}
                ucNoOfAttempts++;
                if (ucNoOfAttempts > ucNoOfRetries) 
		{
                    ucNoOfAttempts = 0;
                    *fVal = fFinalValue;
                    *pucRespStatus = ucFinalStatusFlag;
                    ucStateF = STATE_CHECK_IDLE_BUS;
                    * pucPCF = 0;
		    if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
		    {
	                    debugSendStr( (UINT8*) "\r RS485 response error, Value = ");
	                    debugSendFloat( fFinalValue, 5, 5);
	                    debugSendStr( (UINT8*) ",  Status = ");
	                    debugSendLong( ucFinalStatusFlag, 2);
		    }
                } else {
                    ucStateF = STATE_CHECK_IDLE_BUS;
                }
            } 
	    else 
	    {
                *fVal = fFinalValue;
                *pucRespStatus = ucFinalStatusFlag;
                ucStateF = STATE_CHECK_IDLE_BUS;
                * pucPCF = 0;

		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
		{
	                debugSendStr( (UINT8*) "\r RS485 respose, Value = ");
	                debugSendFloat( fFinalValue, 5, 5);
	                debugSendStr( (UINT8*) ",  Status = ");
	                debugSendLong( ucFinalStatusFlag, 2);

		}
            }



        }
            break;

        default:
            ucStateF = STATE_CHECK_IDLE_BUS;
            break;
    }


    return SUCCESS;
}

void makeMODUSPacket(UINT8 ucID,UINT8 ucFunctionCode, UINT16 ucRegAdd, UINT32 uiPktValue,UINT8* pucModbusPacket)
{
	UINT8 ucModbusPacket[20];
	UINT8 ucTemp=0;
	UINT8 ucTempB=0;
	UINT8 ucTempA[3];
	ucModbusPacket[0]=ucID;
	ucModbusPacket[1]=ucFunctionCode;

	
	uConvert.uiIntVar=ucRegAdd;
	ucModbusPacket[2]=uConvert.ucArray[1];
	ucModbusPacket[3]=uConvert.ucArray[0];
	uConvert.uiIntVar= (UINT16)uiPktValue;
	ucModbusPacket[4]=uConvert.ucArray[1];
	ucModbusPacket[5]=uConvert.ucArray[0];
	insertCRC16(ucModbusPacket,6);
	
	for(ucTemp=0;ucTemp<8;ucTemp++)
	{
		hexToAsciiHexByte(ucModbusPacket[ucTemp],ucTempA);
		pucModbusPacket[ucTempB++]=ucTempA[0];
		pucModbusPacket[ucTempB++]=ucTempA[1];
	}
	
	pucModbusPacket[ucTempB++]=0x00;
}

UINT8 displayModusRecBuff(void) {
    UINT8 ucCntrF;

    debugSendStr((UINT8*) "\r MODBUS2 BUFF, length ");
    debugSendLong(uartRS485.ucReceiveCount, 3);
    debugSendStr((UINT8*) ", Rec Data : ");
    for (ucCntrF = 0; ucCntrF < uartRS485.ucReceiveCount; ucCntrF++) 
    {
        UINT8 ucTempHexBuff[5];
        intHexToHexBytes(uartRS485.ucRecvBuffer[ucCntrF], ucTempHexBuff);
        debugSendChar( ucTempHexBuff[0]);
        debugSendChar(ucTempHexBuff[1]);
        debugSendStr( (UINT8*) " ");
    }

    return SUCCESS;
}

UINT8 clearModusRecBuff(void) {
    UINT8 ucCntrF;
    //	UARTSendStr(UART_DEBUG,(UINT8*)"\r Rec Data :::");
    for (ucCntrF = 0; ucCntrF < UART_RS485_REC_BUFFER_SIZE; ucCntrF++) {
        uartRS485.ucRecvBuffer[ucCntrF] = 0x00;
    }
    uartRS485.ucReceiveCount = 0;
    return SUCCESS;
}

/*
UINT8 checkCRC16(UINT8 *pPacket, UINT8 ucNoOfBytes) 
{
    UINT16 CheckSum;
    UINT8 ucIndex, ucCntr;
    UINT8 lowCRC;
    UINT8 highCRC;

    CheckSum = 0xffff;
    for (ucIndex = 0; ucIndex < ucNoOfBytes; ucIndex++)
    {
        CheckSum = CheckSum^(UINT16) pPacket[ucIndex];
        for (ucCntr = 8; ucCntr > 0; ucCntr--)
            if ((CheckSum)&0x0001)
                CheckSum = (CheckSum >> 1)^0xa001;
            else
                CheckSum >>= 1;
    }
    highCRC = (UINT8)(CheckSum >> 8);
    CheckSum <<= 8;
    lowCRC = (UINT8)(CheckSum >> 8);

    if ((pPacket[ucNoOfBytes + 1] == highCRC) && (pPacket[ucNoOfBytes] == lowCRC))
        return 0; // sucess
    else
        return 1; // failure
}
*/

UINT8 checkCRC16(UINT8 *pPacket, UINT8 ucNoOfBytes) { 
    UINT16 CheckSum = 0xFFFF; 
    UINT8 ucIndex, ucCntr; 
    UINT8 lowCRC, highCRC; 

    // 1. Calculate the Modbus CRC-16 over the payload
    for (ucIndex = 0; ucIndex < ucNoOfBytes; ucIndex++) { 
        CheckSum ^= (UINT16)pPacket[ucIndex]; 
        for (ucCntr = 8; ucCntr > 0; ucCntr--) {
            if (CheckSum & 0x0001) {
                CheckSum = (CheckSum >> 1) ^ 0xA001; 
            } else {
                CheckSum >>= 1; 
            }
        }
    } 

    // 2. Safely extract high and low bytes using masking
    lowCRC = (UINT8)(CheckSum & 0xFF); 
    highCRC = (UINT8)((CheckSum >> 8) & 0xFF); 

    // 3. Modbus transmits Low Byte first, then High Byte
    if ((pPacket[ucNoOfBytes] == lowCRC) && (pPacket[ucNoOfBytes + 1] == highCRC)) {
        return 0; // Success
    } else {
        return 1; // Failure 
    }
}


void insertCRC16(UINT8 *pPacket, UINT8 ucNoOfBytes) 
{
    UINT16 CheckSum;
    UINT8 ucIndex, ucCntr;
    UINT8 lowCRC;
    UINT8 highCRC;

    CheckSum = 0xffff;
    for (ucIndex = 0; ucIndex < ucNoOfBytes; ucIndex++)
    {
        CheckSum = CheckSum^(UINT16) pPacket[ucIndex];
        for (ucCntr = 8; ucCntr > 0; ucCntr--)
            if ((CheckSum)&0x0001)
                CheckSum = (CheckSum >> 1)^0xa001;
            else
                CheckSum >>= 1;
    }
    highCRC = (UINT8)(CheckSum >> 8);
    CheckSum <<= 8;
    lowCRC = (UINT8)(CheckSum >> 8);
    pPacket[ucNoOfBytes+1]=highCRC;
    pPacket[ucNoOfBytes]=lowCRC;
    
}

float getDataFromModbusPAcket(UINT8 ucRS485Dataype,UINT8 ucMeterType, UINT8* ucModbusData)
{
	float fFinalValue = 0;
	if (ucRS485Dataype == RS485_DATATYPE_UINT8) 
	{
		uConvert.ucArray[0] = ucModbusData[0];
                fFinalValue = (float) uConvert.ucArray[0];
        }
	else if (ucRS485Dataype == RS485_DATATYPE_UINT16) 
	{
	        uConvert.ucArray[0] = ucModbusData[1];
	        uConvert.ucArray[1] = ucModbusData[0];
	        fFinalValue = (float) uConvert.uiIntVar;
	}
	else if (ucRS485Dataype == RS485_DATATYPE_INT16) 
	{
                uConvert.ucArray[0] = ucModbusData[1];
                uConvert.ucArray[1] = ucModbusData[0];
                fFinalValue = (float) uConvert.iIntVar;
	}
	else if (ucRS485Dataype == RS485_DATATYPE_UINT32) 
	{
                if (ucMeterType == 0) {
                    uConvert.ucArray[0] = ucModbusData[3];
                    uConvert.ucArray[1] = ucModbusData[2];
                    uConvert.ucArray[2] = ucModbusData[1];
                    uConvert.ucArray[3] = ucModbusData[0];
                } else {
                    uConvert.ucArray[0] = ucModbusData[1];
                    uConvert.ucArray[1] = ucModbusData[0];
                    uConvert.ucArray[2] = ucModbusData[3];
                    uConvert.ucArray[3] = ucModbusData[2];
                }
                fFinalValue = (float) uConvert.ulLongVar;
        }
	else if (ucRS485Dataype == RS485_DATATYPE_INT32) 
	{
                if (ucMeterType == 0) {
                    uConvert.ucArray[0] = ucModbusData[3];
                    uConvert.ucArray[1] = ucModbusData[2];
                    uConvert.ucArray[2] = ucModbusData[1];
                    uConvert.ucArray[3] = ucModbusData[0];
                } else {
                    uConvert.ucArray[0] = ucModbusData[1];
                    uConvert.ucArray[1] = ucModbusData[0];
                    uConvert.ucArray[2] = ucModbusData[3];
                    uConvert.ucArray[3] = ucModbusData[2];
                }
                fFinalValue = (float) uConvert.lLongVar;
        }
	else if (ucRS485Dataype == RS485_DATATYPE_F32) 
	{
                if (ucMeterType == 0) {
                    uConvert.ucArray[0] = ucModbusData[3];
                    uConvert.ucArray[1] = ucModbusData[2];
                    uConvert.ucArray[2] = ucModbusData[1];
                    uConvert.ucArray[3] = ucModbusData[0];
                } else {
                    uConvert.ucArray[0] = ucModbusData[1];
                    uConvert.ucArray[1] = ucModbusData[0];
                    uConvert.ucArray[2] = ucModbusData[3];
                    uConvert.ucArray[3] = ucModbusData[2];
                }
                fFinalValue = (float) uConvert.fFloatVar;
        }

	//Added on for F64	
        else if (ucRS485Dataype == RS485_DATATYPE_F64)
        {
                UINT8  f64[8];
                UINT32 ulHi;
                INT32  lExp;
                UINT32 ulMant;
                if (ucMeterType == 0) {
                        f64[0]=ucModbusData[7]; f64[1]=ucModbusData[6];
                        f64[2]=ucModbusData[5]; f64[3]=ucModbusData[4];
                        f64[4]=ucModbusData[3]; f64[5]=ucModbusData[2];
                        f64[6]=ucModbusData[1]; f64[7]=ucModbusData[0];
                } else {
                        f64[0]=ucModbusData[1]; f64[1]=ucModbusData[0];
                        f64[2]=ucModbusData[3]; f64[3]=ucModbusData[2];
                        f64[4]=ucModbusData[5]; f64[5]=ucModbusData[4];
                        f64[6]=ucModbusData[7]; f64[7]=ucModbusData[6];
                }
                ulHi = ((UINT32)f64[7]<<24)|((UINT32)f64[6]<<16)|((UINT32)f64[5]<<8)|(UINT32)f64[4];
                lExp = (INT32)((ulHi >> 20) & 0x7FFu);
                if (lExp == 0x7FF) {
                        uConvert.ucArray[3]=(UINT8)((f64[7]&0x80u)|0x7Fu);
                        uConvert.ucArray[2]=0x80u; uConvert.ucArray[1]=0x00u; uConvert.ucArray[0]=0x00u;
                } else if (lExp == 0) {
                        uConvert.ulLongVar = 0;
                } else {
                        lExp = lExp - 1023 + 127;
                        if (lExp >= 0xFF) {
                                uConvert.ucArray[3]=(UINT8)((f64[7]&0x80u)|0x7Fu);
                                uConvert.ucArray[2]=0x80u; uConvert.ucArray[1]=0x00u; uConvert.ucArray[0]=0x00u;
                        } else if (lExp <= 0) {
                                uConvert.ulLongVar = 0;
                        } else {
                                ulMant = ((ulHi & 0x000FFFFFu) << 3) | ((UINT32)f64[3] >> 5);
                                uConvert.ulLongVar = ((UINT32)(f64[7] & 0x80u) << 24)
                                                   | ((UINT32)(UINT8)lExp << 23)
                                                   | (ulMant & 0x7FFFFFu);
                        }
                }
                fFinalValue = uConvert.fFloatVar;
        }
	//Added on for F64 till here
	
	

	return fFinalValue;
}
