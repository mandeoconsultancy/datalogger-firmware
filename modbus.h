#ifndef _MODBUS_H_
#define _MODBUS_H_


#include "global.h"
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"

#include "global.h"

#define RS485_RESP_STAT_NOP		0
#define RS485_RESP_STAT_OK		1
#define RS485_RESP_STAT_TIMEOUT		2
#define RS485_RESP_STAT_ERR		3
#define RS485_RESP_STAT_ERR_CRC		4
#define RS485_RESP_STAT_ERR_EXCP	5
#define RS485_RESP_LINE_BUYS		6


#define RS485_MODBUS_RTU 0
#define RS485_MODBUS_ASCII 1

#define RS485_DATATYPE_INT8 	0
#define RS485_DATATYPE_UINT8 	1
#define RS485_DATATYPE_UINT16 	2
#define RS485_DATATYPE_INT16 	3
#define RS485_DATATYPE_UINT32 	4
#define RS485_DATATYPE_INT32 	5
#define RS485_DATATYPE_F32 	6
#define RS485_DATATYPE_F64	7
#define RS485_DATATYPE_COIL_RESP 10




UINT8 checkCRC16(UINT8 *pPacket, UINT8 ucNoOfBytes);
void insertCRC16(UINT8 *pPacket, UINT8 ucNoOfBytes);
UINT8 ucCheckLCR(UINT8 *pucPacket, UINT8 ucNoOfBytes);
UINT8 displayModusRecBuff(void);
UINT8 displayModusRecBuffASCII(void);
UINT8 clearModusRecBuff(void);
UINT8 processRS485Packet(UINT8* pucPCF, UINT8 ucMeterType, UINT8 ucDataType, UINT8 ucBaudF, UINT8 ucDataBitsF, UINT8 ucParity, UINT8 ucStopBits,UINT16 uiTimeout,UINT8 ucDeviceAddress,UINT8 ucFunctionCode,UINT16 ucRegisterAddress, UINT8* pucRespStatus, F32* fVal, UINT8 ucNoOfRetries) ;
void makeMODUSPacket(UINT8 ucID,UINT8 ucFunctionCode, UINT16 ucRegAdd, UINT32 uiPktValue,UINT8* pucModbusPacket);
float getDataFromModbusPAcket(UINT8 ucRS485Dataype,UINT8 ucMeterType, UINT8* ucModbusData);

#endif