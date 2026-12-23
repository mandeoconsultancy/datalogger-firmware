#ifndef __FLASH_H_
#define __FLASH_H_

#include "global.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"



#define FLASH_CMD_READ 				0X03
#define FLASH_CMD_READ_STATUS 			0X05
#define FLASH_CMD_WRITE_ENABLE 			0X06
#define FLASH_CMD_WRITE_PAGE 			0X02
#define FLASH_CMD_SECTOR_ERASE 			0X20
#define FLASH_CMD_UNLOCK_GLOBAL_PRO_BLOCK 	0X98
#define FLASH_CMD_JEDEC_ID		 	0x9F


#define FLASH_TIMEOUT_WRITE_CHAR_MS 		5
#define FLASH_TIMEOUT_SECTOR_ERASE_MS 		250
#define FLASH_SIZE_SECTOR 			4096






typedef struct
{
    UINT8 manufacturerID;
    UINT8 memoryType;
    UINT8 memoryCapacity;
    UINT8 ucDummy;
    
    UINT16 uiTimerMs;
} FLASH_INFO;

extern FLASH_INFO flash;






UINT8 flashReadID(FLASH_INFO *id);
UINT8 flashUnlockGlobalProtection(void);
UINT8 flashWaitFillWriteBusy(UINT16 ucTimeroutMs);
UINT8 flashReadStatusRegister(UINT8* ucData);
UINT8 flashReadChar(UINT32 uLAdd,  UINT8* pucData);
UINT8 flashReadCharMulti(UINT32 uLAdd,UINT8 ucLength,  UINT8* pucData);\

UINT8 flashEnableWriteSatusRegister(void);
UINT8 flashWriteChar(UINT32 uLAdd, UINT8 ucData);
UINT8 flashWriteCharMulti(UINT32 uLAdd,UINT16 uiLength,  UINT8* pucData);

UINT8 flashSectorErase(UINT32 address);

void testFlash();

#endif