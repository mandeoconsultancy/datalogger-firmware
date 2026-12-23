#ifndef _EEPROM_H_
#define _EEPROM_H_

#include "global.h"
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"

#define EEPROM_ADD  0XA8

extern UINT8 ucI2CFlag;
extern UINT8 ucI2CError;



UINT8 writeExtEEPROMFloat(UINT16 uiLocAddress,float fData);
UINT8 readExtEEPROMFloat(UINT16 uiLocAddress, float *fData);

UINT8 writeExtEEPROMLong(UINT16 uiLocAddress,UINT32 ulData);
UINT8 readExtEEPROMLong(UINT16 uiLocAddress,UINT32* pulData);

UINT8 writeExtEEPROMInt(UINT16 uiLocAddress,UINT16 uiData);
UINT8 readExtEEPROMInt(UINT16 uiLocAddress,UINT16* puiData);

UINT8 writeExtEEPROMArray(UINT16 uiLocationStart, UINT8* pucData,UINT16 uiLength);
UINT8 readExtEEPROMArray(UINT16 uiLocationStart,UINT8* pucData,UINT16 uiLength);

UINT8 writeExtEEPROMChar(UINT16 uiLocAddress,UINT8 ucData);
UINT8 readExtEEPROMChar(UINT16 uiLocAddress,UINT8* ucData);

UINT8 writeExtEEPROM( UINT8 ucDeviceAddress,UINT8 ucLocAddressH,UINT8 ucLocAddressL,UINT8 ucData);
UINT8 readExtEEPROM(UINT8 ucDeviceAddress,UINT8 ucLocAddressH,UINT8 ucLocAddressL,UINT8* ucReadData);

#endif
