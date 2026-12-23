#include "flash.h"
#include "global.h"
#include "spi.h"
#include "delay.h"
#include "uart.h"
#include "logger.h"
#include "generalFunctions.h"


#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"



FLASH_INFO flash;




UINT8 flashReadID(FLASH_INFO *id)
{
    CE_LOW;
    SPITransmit(FLASH_CMD_JEDEC_ID);
    SPIReceive(&id->manufacturerID);
    SPIReceive(&id->memoryType);
    SPIReceive(&id->memoryCapacity);
    CE_HIGH;
    
    flashUnlockGlobalProtection();
    return SUCCESS;
}

UINT8 flashUnlockGlobalProtection(void)
{
	flashEnableWriteSatusRegister();
	CE_LOW;
    	SPITransmit(FLASH_CMD_UNLOCK_GLOBAL_PRO_BLOCK);
    	CE_HIGH;
	return SUCCESS;
}


UINT8 flashWaitFillWriteBusy(UINT16 ucTimeroutMs)
{
	UINT8 ucStatusR;
	flashReadStatusRegister(&ucStatusR);
	flash.uiTimerMs=ucTimeroutMs;
	while (ucStatusR & 0x01)
	{
		 R_WDT_Restart();  
		flashReadStatusRegister(&ucStatusR);
		
		if(flash.uiTimerMs==0)
			return FAILURE;
	}
	return SUCCESS;
}
UINT8 flashReadStatusRegister(UINT8* ucData)
{
	UINT8 ucReturnValue;
	CE_LOW;
	SPITransmit(FLASH_CMD_READ_STATUS);
	SPIReceive(&ucReturnValue);
	*ucData =ucReturnValue;
	CE_HIGH;
	return SUCCESS;
}

UINT8 flashReadChar(UINT32 uLAdd,  UINT8* pucData)
{
	UINT8 ucReturnValue;
	CE_LOW;
	SPITransmit(FLASH_CMD_READ);
	SPITransmit((UINT8)((uLAdd & 0xFFFFFF) >> 16));
	SPITransmit((UINT8)((uLAdd & 0xFFFF) >> 8));
	SPITransmit((UINT8)(uLAdd & 0xFF));
	SPIReceive(&ucReturnValue);
	*pucData=ucReturnValue;	
	CE_HIGH;
	return SUCCESS;
}

UINT8 flashReadCharMulti(UINT32 uLAdd,UINT8 ucLength,  UINT8* pucData)
{
	UINT8 ucCntrF;
	CE_LOW;
	SPITransmit(FLASH_CMD_READ);
	SPITransmit((UINT8)((uLAdd & 0xFFFFFF) >> 16));
	SPITransmit((UINT8)((uLAdd & 0xFFFF) >> 8));
	SPITransmit((UINT8)(uLAdd & 0xFF));
	
	for ( ucCntrF = 0; ucCntrF < ucLength; ucCntrF++)
	{
		SPIReceive(&pucData[ucCntrF]);
		R_WDT_Restart();
	}
	CE_HIGH;
	return SUCCESS;
}

UINT8 flashEnableWriteSatusRegister(void)
{
	UINT8 ucReturnValue;
	CE_LOW;
	SPITransmit(FLASH_CMD_WRITE_ENABLE);
	CE_HIGH;
	return SUCCESS;
}
UINT8 flashWriteChar(UINT32 uLAdd, UINT8 ucData)
{
	UINT8 ucStatus;
	
	
	if ((uLAdd & (FLASH_SIZE_SECTOR - 1)) == 0)
	{
		flashSectorErase(uLAdd);
	}
	
	//flashUnlockGlobalProtection();
	flashEnableWriteSatusRegister();
	
	
	CE_LOW;
	SPITransmit(FLASH_CMD_WRITE_PAGE);
	SPITransmit((UINT8)((uLAdd & 0xFFFFFF) >> 16));
	SPITransmit((UINT8)((uLAdd & 0xFFFF) >> 8));
	SPITransmit((UINT8)(uLAdd & 0xFF));
	SPITransmit(ucData);	
	CE_HIGH;
	return flashWaitFillWriteBusy(FLASH_TIMEOUT_WRITE_CHAR_MS);
}

UINT8 flashWriteCharMulti(UINT32 uLAdd,UINT16 uiLength,  UINT8* pucData)
{
	while(uiLength)
	{
		flashWriteChar(uLAdd, *pucData++);
		uLAdd++;
		uiLength--;
		
	}
	return SUCCESS;
}

UINT8 flashSectorErase(UINT32 address)
{
	UINT8 ucStatusReg;
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) )
	{
		debugSendStr((UINT8C*)"\r\n flashSectorErase, Address ");	
		debugSendLong(address,8);
		
	}	
	
//    flashUnlockGlobalProtection();		
    flashEnableWriteSatusRegister();
    //flashReadStatusRegister(&ucStatusReg);
	
    CE_LOW;
    SPITransmit(FLASH_CMD_SECTOR_ERASE);
    SPITransmit((address >> 16) & 0xFF);
    SPITransmit((address >> 8) & 0xFF);
    SPITransmit(address & 0xFF);
    CE_HIGH;

    return flashWaitFillWriteBusy(FLASH_TIMEOUT_SECTOR_ERASE_MS);
}


void testFlash()
{
	UINT32 ulMaxLocation = 0x7FFFFF;
	UINT32 ulLocation=0;
	UINT32 readWriteSize=100;
	UINT8 ucWrData=5;
	UINT8 ucRdData=0;
	
	UINT16 uiCntr=0;
	debugSendStr((UINT8C*)"\r\nTesting flash");
	flagsDebug.ucDebugMode=DEBUG_MODE_ALL;
	
	flashSectorErase(0);
	
	flashReadCharMulti(ulLocation,readWriteSize,ucGeneralPurposeBuffer);
	for(ulLocation=0;ulLocation<ulMaxLocation;ulLocation=ulLocation+readWriteSize)
	{
		R_WDT_Restart();  
	
		
		debugSendStr((UINT8C*)"\r\n Loc  : ");
		debugSendLong(ulLocation,8);	
		
		
		fillBufferWithValue(ucGeneralPurposeBuffer,readWriteSize,ucWrData);
		flashWriteCharMulti(ulLocation,readWriteSize,ucGeneralPurposeBuffer);
		delayMs(100);
		fillBufferWithValue(ucGeneralPurposeBuffer,readWriteSize,0xff);
		flashReadCharMulti(ulLocation,readWriteSize,ucGeneralPurposeBuffer);
		
		for(uiCntr=0;uiCntr<readWriteSize;uiCntr++)
		{
			if(ucGeneralPurposeBuffer[uiCntr]!= ucWrData)	
			{
				debugSendStr((UINT8C*)"\r\n Error , Loc  : ");
		  		debugSendLong(uiCntr,8);
			}
		}
		
		ucWrData++;
		
	}
	
}


