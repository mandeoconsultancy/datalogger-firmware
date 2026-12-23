#ifndef _GENERAL_FUNCTIONS_H
#define _GENERAL_FUNCTIONS_H

#include "global.h"

#define GENERAL_PURPOSE_BUFF_SIZE	1024

typedef union{
    long lLongVar;
    unsigned  long ulLongVar;
    float fFloatVar;
    int iIntVar;
    unsigned  int uiIntVar;
    unsigned char ucArray[4];
    unsigned char ucCharVal;
}CONVERSION;

extern CONVERSION uConvert; // used throught the code
extern UINT8 ucGeneralPurposeBuffer[GENERAL_PURPOSE_BUFF_SIZE];

UINT8 getStrLength( UINT8 *pucStr,UINT32 *pulLen);
UINT8 intToASCIIStr(UINT32 ulData,UINT8 ucNoOfDigits,UINT16 ucSizeOfStr, UINT8* pucStr);
UINT8 intToArray(UINT32 ulData,UINT8 ucNoOfDigits,UINT16 ucSizeOfArray,UINT8* pucArray);
UINT8 intToArrayInHex(UINT32 ulData,UINT8 ucDataType,UINT16 ucSizeOfArray,UINT8* pucArray);
UINT8 floatToASCIIStr(float fData,UINT8 ucNoOfDigitsReal, UINT8 ucNoOfDigitsFraction,UINT16 ucSizeOfStr, UINT8* pucStr);
UINT8 floatToArray(F32 fData,UINT8 ucNoOfDigitsReal,UINT8 ucNoOfDigitsFraction,UINT16 ucSizeOfArray, UINT8* pucArray);
UINT8 searchString(UINT8* ucSourceString,UINT16 uiSourceLength,UINT8* ucDestStr,UINT16 uiDestStrLength,UINT16* uiLoc);
UINT8 copyString(UINT8 *pucStr1,UINT16 ucStr1Length,const UINT8 *pucStr2);
UINT8 concatStirngsToStr1(UINT8* pucStr1,UINT8* pucStr2,UINT16 ucSizeOfString1);
void clearGeneralPurposeBuffer(void);
UINT8 ASCIIHexToNumber(UINT8* inputStr,UINT8 ucDataType);

UINT8 getParameterFromJsonString(UINT8* pucJsonString,UINT8* pucParameter,UINT8* pucValue,UINT16 uiMaxLengthOfParaValue);


unsigned char hexToDecimal(unsigned char ucChar);
unsigned char floatToArrayInHex(float fData,unsigned char ucSizeOfArray, unsigned char* pucArray);
unsigned char hexToFloat(unsigned char* pucArray,float *pfNum);

UINT8 isStringsEqual(UINT8* pusStr1,UINT8* pusStr2);

void fillBufferWithValue(UINT8* pucValue, UINT16 uiBufferSize, UINT8 ucValue);
unsigned char floatToASCIIHexStr(float fData,unsigned char ucLengthOfString, unsigned char* pucStr);
UINT8 floatHexToHexBytes(F32 fNumber,UINT8* pucOutBufferF);
UINT8 hexToAsciiHexByte(UINT8 ucInchar, UINT8* pucOutBuffer);
unsigned char nibbleToAscii(unsigned char ucNibble);

UINT16 convAsciiIntToInt (unsigned char * pucStr,unsigned char ucNoOfDigits);
UINT8 intHexToHexBytes(UINT16 uiNumber,UINT8* pucOutBufferF);


UINT8 getNoOfDigits(UINT32 ulNumber);

void formatAlarmValue(F32 fVal, UINT8* pucBuf, UINT8 ucBufMax);


#endif