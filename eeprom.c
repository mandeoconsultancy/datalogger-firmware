#include "eeprom.h"
#include "delay.h"
#include "global.h"
#include "generalfunctions.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_serial.h"

#define MAX_WRITE_CHAR 10

UINT8 ucI2CFlag;
UINT8 ucI2CError;

UINT8 writeExtEEPROMFloat(UINT16 uiLocAddress,float fData)
{
	UINT8 pucData[4],pucAddress[2],ucStatus;
	UINT8 ucCntr = 0;
	UINT16 uiAddress = 0;

	floatToArrayInHex(fData,4, pucData);					//Convert Float to Hex
	uiAddress = uiLocAddress;
	for(ucCntr = 0; ucCntr < 4 ; ucCntr++ )
	{
		intToArrayInHex(uiAddress,2,2,pucAddress);			//Split the 16bit address to two 8bit chunks
		ucStatus=writeExtEEPROM(EEPROM_ADD,pucAddress[1],pucAddress[0],pucData[ucCntr]);
		if(ucStatus == 1)
			return FAILURE;
		uiAddress++;
	}
	return SUCCESS;
}

UINT8 readExtEEPROMFloat(UINT16 uiLocAddress, float *fData)
{
	UINT8 pucData[4],pucAddress[2],ucStatus;
	UINT8 ucCntr = 0;
	UINT16 uiAddress = 0;

	uiAddress = uiLocAddress;

	for(ucCntr = 0;ucCntr < 4;ucCntr++)
	{
		intToArrayInHex(uiAddress,2,2,pucAddress);			//Split the 16bit address to two 8bit chunks
		ucStatus=readExtEEPROM(EEPROM_ADD,pucAddress[1],pucAddress[0],&pucData[ucCntr]);
		if(ucStatus == 1)
			return FAILURE;
		uiAddress++;
	}
	hexToFloat(pucData,fData);
	return SUCCESS;
}

UINT8 writeExtEEPROMLong(UINT16 uiLocAddress,UINT32 ulData)
{
	UINT8 ucStat, ucData;
	UINT32 ulTemp;
	
	ulTemp = ulData;
	ucData = (UINT8)(ulTemp % 0x100);
	ucStat=writeExtEEPROMChar((UINT16) uiLocAddress, (UINT8) ucData);
	if (ucStat==FAILURE)
		return FAILURE;
	
	ulTemp = (ulData / 0x100);
	ucData = (UINT8)(ulTemp % 0x100);
	ucStat=writeExtEEPROMChar((UINT16) (uiLocAddress+1), (UINT8) ucData);
	if (ucStat==FAILURE)
		return FAILURE;
	
	ulTemp = (ulTemp / 0x100);
	ucData = (UINT8)(ulTemp % 0x100);
	ucStat=writeExtEEPROMChar((UINT16) (uiLocAddress+2), (UINT8) ucData);
	if (ucStat==FAILURE)
		return FAILURE;

	ulTemp = (ulTemp / 0x100);
	ucData = (UINT8)(ulTemp % 0x100);
	ucStat=writeExtEEPROMChar((UINT16) (uiLocAddress+3), (UINT8) ucData);
	if (ucStat==FAILURE)
		return FAILURE;

	return SUCCESS;
}


UINT8 readExtEEPROMLong(UINT16 uiLocAddress,UINT32* pulData)
{
	UINT8 ucStat, ucData;
	UINT32 ulTemp;
	
	ucData=0;
	ucStat = readExtEEPROMChar((UINT16) (uiLocAddress+3), &ucData);
	if(ucStat==FAILURE)
		return;
	ulTemp = ucData;
	
	ucStat = readExtEEPROMChar((UINT16) (uiLocAddress+2), &ucData);
	if(ucStat==FAILURE)
		return;
	ulTemp = ulTemp * 0x100 + ucData;
	
	ucStat = readExtEEPROMChar((UINT16) (uiLocAddress+1), &ucData);
	if(ucStat==FAILURE)
		return;
	ulTemp = ulTemp * 0x100 + ucData;
	
	ucStat = readExtEEPROMChar((UINT16) (uiLocAddress), &ucData);
	if(ucStat==FAILURE)
		return;
	ulTemp = ulTemp * 0x100 + ucData;
	*pulData = ulTemp;
	
	return SUCCESS;
}

UINT8 writeExtEEPROMInt(UINT16 uiLocAddress,UINT16 uiData)
{
	UINT8 ucStat;
	
	ucStat=writeExtEEPROMChar((UINT16) uiLocAddress, (UINT8) (uiData % 0x100));
	if (ucStat==FAILURE)
		return FAILURE;
	writeExtEEPROMChar( (UINT16) (uiLocAddress+1), (UINT8) (uiData / 0x100));
	if (ucStat==FAILURE)
		return FAILURE;
	
	return SUCCESS;
}


UINT8 readExtEEPROMInt(UINT16 uiLocAddress,UINT16* puiData)
{
	UINT8 ucStat, ucData;
	
	*puiData=0;
	ucStat = readExtEEPROMChar( (UINT16) (uiLocAddress+1), &ucData);
	if(ucStat==FAILURE)
		return;
	*puiData = ucData;
	ucStat = readExtEEPROMChar( (UINT16) (uiLocAddress), &ucData);
	if(ucStat==FAILURE)
	{
		*puiData=0;
		return;
	}
	*puiData = (*puiData) * 0x100 + ucData;
	return SUCCESS;
}



UINT8 writeExtEEPROMArray(UINT16 uiLocationStart, UINT8* pucData,UINT16 uiLength)
{
	UINT16 uiCounterData = 0;
	UINT8 ucDataCounter=0;
	UINT8 ucCounter=0;
	
		
	for(uiCounterData=0;uiCounterData<uiLength;uiCounterData++)
	{
		writeExtEEPROMChar(uiLocationStart+uiCounterData,*pucData++);
	}
	return SUCCESS;														// Write was sucessful and device ready for another write
}


UINT8 readExtEEPROMArray(UINT16 uiLocationStart,UINT8* pucData,UINT16 uiLength)
{
	UINT16 uiCounterData = 0;
	UINT8 ucDataCounter=0;
	UINT8 ucCounter=0;
	UINT8 ucData=0;
		
	for(uiCounterData=0;uiCounterData<uiLength;uiCounterData++)
	{
		readExtEEPROMChar(uiLocationStart+uiCounterData,&ucData);
		*pucData=ucData;
		pucData++;
	}
	return SUCCESS;													// Write was sucessful and device ready for another write
}



UINT8 writeExtEEPROMChar(UINT16 uiLocAddress,UINT8 ucData)
{
	UINT8 pucAddress[2],ucStat;
	intToArrayInHex(uiLocAddress,2,2,pucAddress);						// Split 16-bit address into 8-bit chucks
	ucStat = writeExtEEPROM(EEPROM_ADD,pucAddress[1],pucAddress[0],ucData);
        
	if(ucStat == 1)
		return FAILURE;
	return SUCCESS;
}


UINT8 readExtEEPROMChar(UINT16 uiLocAddress,UINT8* ucData)
{
	UINT8 pucAddress[2],ucStat;
	 R_WDT_Restart();
	intToArrayInHex(uiLocAddress,2,2,pucAddress);						// Split 16-bit address into 8-bit chucks
	ucStat = readExtEEPROM(EEPROM_ADD,pucAddress[1],pucAddress[0],ucData);
	if(ucStat == 1)
		return FAILURE;
	return SUCCESS;
}




UINT8 writeExtEEPROM( UINT8 ucDeviceAddress,UINT8 ucLocAddressH,UINT8 ucLocAddressL,UINT8 ucData)
{

	unsigned char ucTraBuf[3];
	 R_WDT_Restart();
	
	ucTraBuf[0]=ucLocAddressH;
	ucTraBuf[1]=ucLocAddressL;
	ucTraBuf[2]=ucData;
	
	ucI2CFlag=0;	
	R_IICA0_Master_Send(ucDeviceAddress,&ucTraBuf[0],3,0);		
	while(ucI2CFlag==0);
	
	R_IICA0_Stop_condition();
	
	delayMs(10);
	return SUCCESS;														// Write was sucessful and device ready for another write
}



UINT8 readExtEEPROM(UINT8 ucDeviceAddress,UINT8 ucLocAddressH,UINT8 ucLocAddressL,UINT8* ucReadData)
{

	unsigned char ucStatus=FAILURE,ucTemp;
	unsigned char ucLowNibble,ucHighNibble;
	unsigned char ucTempData;


	unsigned char ucDataAdd[2];//=ucRTCREGAddress;
	ucDataAdd[0]=ucLocAddressH;
	ucDataAdd[1]=ucLocAddressL;
	
	ucI2CFlag=0;	
	R_IICA0_Master_Send(ucDeviceAddress,&ucDataAdd[0],2,0);		
	while(ucI2CFlag==0);

	ucI2CFlag=0;
	R_IICA0_Master_Receive(ucDeviceAddress,&ucTempData,1,0);
	while(ucI2CFlag==0);
	R_IICA0_Stop_condition();
	
	delay10Us(10);
	
	*ucReadData = ucTempData;

	return 0;

}








