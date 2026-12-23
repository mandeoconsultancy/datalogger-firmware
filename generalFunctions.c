#include "generalfunctions.h"
#include "global.h"

CONVERSION uConvert;
UINT8 ucGeneralPurposeBuffer[GENERAL_PURPOSE_BUFF_SIZE];


UINT8 getParameterFromJsonString(UINT8* pucJsonString,UINT8* pucParameter,UINT8* pucValue,UINT16 uiMaxLengthOfParaValue)
{
	UINT8 ucStatus =0;
	UINT8 ucData =0;
	UINT32 ulCounter =0;
	UINT16 uiCounterLength =0;
	UINT32 ulSourceStringLength =0;
	UINT32 ulParameterLength =0;
	UINT16 uiLocation =0;
	UINT32 ulScan =0;
	getStrLength( pucJsonString,&ulSourceStringLength);
	getStrLength( pucParameter,&ulParameterLength);
	ucStatus = searchString(pucJsonString,(UINT16)ulSourceStringLength,pucParameter,(UINT16)ulParameterLength,&uiLocation);
	/* Advance past any partial (prefix) match: the character immediately after the
	   matched key text must be '"' to confirm an exact JSON key boundary. */
	while(ucStatus==SUCCESS && pucJsonString[uiLocation+ulParameterLength] != '"')
	{
		UINT16 uiSearchFrom = uiLocation + 1;
		ucStatus = searchString(pucJsonString+uiSearchFrom,(UINT16)(ulSourceStringLength-uiSearchFrom),pucParameter,(UINT16)ulParameterLength,&uiLocation);
		if(ucStatus==SUCCESS)
			uiLocation += uiSearchFrom;
	}
	if(ucStatus==SUCCESS)
	{
		/* Detect JSON null: scan past "key" to find ':', skip whitespace;
		   if first real character is 'n' the value is null — treat as absent. */
		for(ulScan = uiLocation + ulParameterLength + 1; ulScan < ulSourceStringLength; ulScan++)
		{
			if(pucJsonString[ulScan] == ':')
			{
				ulScan++;
				while(ulScan < ulSourceStringLength && pucJsonString[ulScan] == ' ')
					ulScan++;
				if(pucJsonString[ulScan] == 'n')
					return FAILURE;
				break;
			}
		}

		//loop till you get the fist "
		for(ulCounter=uiLocation+2+ulParameterLength;ulCounter<ulSourceStringLength;ulCounter++)
		{
			ucData= pucJsonString[ulCounter];
			if(ucData=='"')
			{
				break;
			}
		}
		for(ulCounter=ulCounter+1;ulCounter<ulSourceStringLength;ulCounter++)
		{
			ucData= pucJsonString[ulCounter];	
			if(ucData=='"')
			{
				*pucValue = 0x00;	
				return SUCCESS;
			}
			*pucValue++ = ucData;
			
			
			uiCounterLength++;
			if(uiCounterLength>=uiMaxLengthOfParaValue)
			{
				return FAILURE;
			}
		}
	}
	return FAILURE;
}


UINT8 getStrLength( UINT8 *pucStr,UINT32 *pulLen)
{
	UINT8 *pucStrCopy;

	pucStrCopy = pucStr;
	while(*pucStr)
	{
		pucStr++;
	}
	*pulLen = pucStr - pucStrCopy;
	return SUCCESS;
}
UINT8 intToASCIIStr(UINT32 ulData,UINT8 ucNoOfDigits,UINT16 ucSizeOfStr, UINT8* pucStr)
{
  	if(ucNoOfDigits == 0 )
  		return FAILURE;

  	if( ucSizeOfStr <= ucNoOfDigits )	// check whether array is long enough to contain any possible value (unsigned long)
  		return FAILURE;

	intToArray(ulData, ucNoOfDigits, ucSizeOfStr, pucStr);

	pucStr += (ucNoOfDigits);			// Increment pointer to 'ucNoOfDigits' of bytes
	* pucStr = '\0';					// Null terminate the string

	return SUCCESS;
}
UINT8 intToArray(UINT32 ulData,UINT8 ucNoOfDigits,UINT16 ucSizeOfArray,UINT8* pucArray)
{
	UINT32 ulDataCopy;
	UINT8 ucIndex,ucCntr;
	UINT32 ucStrLen;
  	UINT8 ulDataArray[11] = {0};

  	// check whether array is long enough to contain any possible value
  	if( ucSizeOfArray < ucNoOfDigits )
  		return FAILURE;
	// return failure if no. of digits is 0
	if ( ucNoOfDigits == 0 )
		return FAILURE;
	ulDataCopy = ulData;
	// convert number to string and copy to data array
	ucIndex = 0;
	while(ulDataCopy)
	{
		ulDataArray[ucIndex++] = (unsigned char)(ulDataCopy % 10) +  '0';
		ulDataCopy /= 10;
	}
	// get string length
	 ucStrLen = ucIndex;
	// pad left of the string with zeroes if required
	if (ucNoOfDigits > ucStrLen)
	{
		for(ucIndex = 0; ucIndex < (ucNoOfDigits - ucStrLen) ; ucIndex++)
		{
			*pucArray++ = '0';
		}
	}
	// reverse string and copy to memory array
	if (ucNoOfDigits > ucStrLen)
		ucIndex = (unsigned char)ucStrLen;
	else if (ucNoOfDigits <= ucStrLen)
		ucIndex = ucNoOfDigits;
 	for(ucCntr = 0; ucCntr < (ucNoOfDigits) && (ucIndex>0); ucCntr++)
	{
		ucIndex -=1;
		*pucArray++ = (char)ulDataArray[ucIndex];
	}
	return SUCCESS;
}
UINT8 intToArrayInHex(UINT32 ulData,UINT8 ucDataType,UINT16 ucSizeOfArray,UINT8* pucArray)
{
	UINT8 *pulData;

	// check whether ucDatatype = 1,2,3
	if( (ucDataType == 0 )  || ( ucDataType >3 ))
		return FAILURE;
	if(ucSizeOfArray == 0)
		return FAILURE;

	if((ucDataType == 1) && (ucSizeOfArray <1))
		return FAILURE;
	if((ucDataType == 2) && (ucSizeOfArray <2))
		return FAILURE;
	if((ucDataType==3) && (ucSizeOfArray <4))
		return FAILURE;

	pulData = (unsigned char *)&ulData;

	if(ucDataType == 3)					// Gets each byte of log type data in hex
	{
		*pucArray++ = *pulData++;
		*pucArray++ = *pulData++;
		*pucArray++ = *pulData++;
		*pucArray = *pulData;
	}
	else if(ucDataType == 2)			// Get each byte of integer type data in hex
	{
		*pucArray++ = *pulData++;
		*pucArray = *pulData;
	}
	else if(ucDataType == 1)		  // Get each byte of char type data in hex
	{
		*pucArray = *pulData;
	}

	return SUCCESS;
}
UINT8 floatToASCIIStr(float fData,UINT8 ucNoOfDigitsReal, UINT8 ucNoOfDigitsFraction,UINT16 ucSizeOfStr, UINT8* pucStr)
{
	if(ucNoOfDigitsReal == 0)
		return FAILURE;

	// Check whether array is long enough to hold any possible value
	if(ucNoOfDigitsFraction > 0)
	{
	 	if( ucSizeOfStr <= (ucNoOfDigitsReal+ucNoOfDigitsFraction+1) )
  			return FAILURE;
 	}
	else if(ucNoOfDigitsFraction == 0)
	{
	 	if( ucSizeOfStr <= (ucNoOfDigitsReal+ucNoOfDigitsFraction) )
  			return FAILURE;
 	}

	// Convert float to ascii string
	floatToArray(fData, ucNoOfDigitsReal, ucNoOfDigitsFraction, ucSizeOfStr, pucStr);

	if(ucNoOfDigitsFraction >0)
		pucStr += (ucNoOfDigitsReal + ucNoOfDigitsFraction+1) ;
	else
		pucStr += (ucNoOfDigitsReal + ucNoOfDigitsFraction) ;

	// null terminate the string
	*pucStr='\0';

	return SUCCESS;
}
UINT8 floatToArray(F32 fData,UINT8 ucNoOfDigitsReal,UINT8 ucNoOfDigitsFraction,UINT16 ucSizeOfArray, UINT8* pucArray)
{
	UINT32 ulIntegerPart = 0;
	UINT32 ulDecimalPart = 1;
	UINT8 ucIndex;

	if(ucNoOfDigitsReal == 0)
		return FAILURE;

	// check whether array is long enough to hold any possible value
	if(ucNoOfDigitsFraction > 0)
	{
	 	if( ucSizeOfArray < (ucNoOfDigitsReal+ucNoOfDigitsFraction+1) )
  			return FAILURE;
 	}
	else if(ucNoOfDigitsFraction == 0)
	{
	 	if( ucSizeOfArray < (ucNoOfDigitsReal+ucNoOfDigitsFraction) )
  			return FAILURE;
 	}

	// get integer part of floating point number
	ulIntegerPart = (unsigned  long) fData;

	// get decimal part of floating point number
	fData = fData - ulIntegerPart;
	for( ucIndex = 0; ucIndex < ucNoOfDigitsFraction; ucIndex++ )
			ulDecimalPart = ulDecimalPart * 10;
	ulDecimalPart = (unsigned  long)(fData * ulDecimalPart);

	// convert integer part to string and copy to memory array
	intToArray( ulIntegerPart, ucNoOfDigitsReal, ucSizeOfArray, pucArray);

	//Increment pointer to 'ucNoOfDigitsReal' of bytes
	pucArray += ucNoOfDigitsReal;

	// insert decimal point at loation ( pucStr + ucNoOfDigitsReal)
	if(ucNoOfDigitsFraction >0)
	{
		*pucArray = '.';
		pucArray++;

		// convert decimal part to string and copy to memory array
		intToArray( ulDecimalPart, ucNoOfDigitsFraction, ucSizeOfArray, pucArray);
	}

	return SUCCESS;
}
void formatAlarmValue(F32 fVal, UINT8* pucBuf, UINT8 ucBufMax)
{
	UINT8 ucSign = 0;
	UINT32 ulInt;
	UINT8 ucDig;
	UINT8 ucOff = 0;

	if(fVal < 0.0f) { ucSign = 1; fVal = -fVal; }

	ulInt = (UINT32)fVal;
	ucDig = getNoOfDigits(ulInt);
	if(ucDig == 0) ucDig = 1;

	if(fVal < 1000000.0f)
	{
		pucBuf[0] = 0x00;
		if(ucSign) { pucBuf[0] = '-'; ucOff = 1; }
		floatToASCIIStr(fVal, ucDig, 2, (UINT8)(ucBufMax - ucOff), pucBuf + ucOff);
		pucBuf[ucOff + ucDig + 3] = 0x00;
	}
	else
	{
		/* exponential: [-]d.dde+EE */
		UINT8 ucExp = 0;
		F32 fMant = fVal;
		UINT32 ulMantInt, ulMantFrac;
		pucBuf[0] = 0x00;
		if(ucSign) { pucBuf[ucOff++] = '-'; }
		while(fMant >= 10.0f) { fMant /= 10.0f; ucExp++; }
		ulMantInt = (UINT32)fMant;
		ulMantFrac = (UINT32)((fMant - (F32)ulMantInt) * 100.0f);
		intToArray(ulMantInt, 1, ucBufMax, pucBuf + ucOff); ucOff++;
		pucBuf[ucOff++] = '.';
		intToArray(ulMantFrac, 2, ucBufMax, pucBuf + ucOff); ucOff += 2;
		pucBuf[ucOff++] = 'e';
		pucBuf[ucOff++] = '+';
		intToArray((UINT32)ucExp, 2, ucBufMax, pucBuf + ucOff); ucOff += 2;
		pucBuf[ucOff] = 0x00;
	}
}

UINT8 searchString(UINT8* ucSourceString,UINT16 uiSourceLength,UINT8* ucDestStr,UINT16 uiDestStrLength,UINT16* uiLoc)
{
	UINT16 uiSCntr = 0;
	UINT16 uiDCntr = 0;
	UINT8  ucFlag  = 0;

	uiDCntr = 0;
	ucFlag = FAILURE;

	for(uiSCntr = 0; uiSCntr<uiSourceLength; uiSCntr++)
	{
	
		if(ucSourceString[uiSCntr] == ucDestStr[uiDCntr])
		{
			if( uiDCntr+1 < uiDestStrLength )
			{
				ucFlag = FAILURE;
				uiDCntr++;

			}
			else
			{
				*uiLoc = uiSCntr-uiDestStrLength+1;
			    ucFlag = SUCCESS;
			    break;
			}
		}
		else
		{
			uiDCntr = 0;
			ucFlag = FAILURE;
		}
	}

	return ucFlag;
}

UINT8 copyString(UINT8 *pucStr1,UINT16 ucStr1Length,const UINT8 *pucStr2)
{
	UINT16 ucStr2Index,ucStr1Index;
	UINT32 ulStr2Length;
	getStrLength(pucStr2,&ulStr2Length);
	if(ulStr2Length==0)
	{
		pucStr1[0]=0x00;
		return SUCCESS;
	}
	
	//check whether index is out of range
	if(ulStr2Length >= ucStr1Length)
	   return FAILURE;
	
	  
 	ucStr1Index = 0;
 	for(ucStr2Index =0 ; ucStr2Index<=ulStr2Length; ucStr2Index++)
 	{
		pucStr1[ucStr2Index] =  pucStr2[ucStr2Index];
 	}
 	
 	return SUCCESS;	
}


UINT8 concatStirngsToStr1(UINT8* pucStr1,UINT8* pucStr2,UINT16 ucSizeOfString1)
{
	UINT32 ucStrLen1=0;	
	UINT32 ucStrLen2=0;
	UINT32 ucCntrF=0;
	getStrLength(pucStr1,&ucStrLen1);
	getStrLength(pucStr2,&ucStrLen2);
	if((ucStrLen1+ucStrLen2)>=ucSizeOfString1)
		return FAILURE;
	
	for(ucCntrF=0;ucCntrF<ucStrLen2;ucCntrF++)
	{
		pucStr1[ucStrLen1+ucCntrF]=pucStr2[ucCntrF];
	}
	pucStr1[ucCntrF+ucStrLen1]=0x00;	
		
	return SUCCESS;
}


void clearGeneralPurposeBuffer(void)
{
	UINT16 uiCntrF=0;
	for(uiCntrF=0;uiCntrF<GENERAL_PURPOSE_BUFF_SIZE;uiCntrF++)
		ucGeneralPurposeBuffer[uiCntrF]=0x00;
}

UINT8 ASCIIHexToNumber(UINT8* inputStr,UINT8 ucDataType)
{
	uConvert.ucArray[0]=0;
	uConvert.ucArray[1]=0;
	uConvert.ucArray[2]=0;
	uConvert.ucArray[3]=0;

	uConvert.ucArray[0]=hexToDecimal(*inputStr++)<<4;
	uConvert.ucArray[0]=uConvert.ucArray[0]|(hexToDecimal(*inputStr++));
	if(ucDataType==0)
		return SUCCESS;

	uConvert.ucArray[1]=hexToDecimal(*inputStr++)<<4;
	uConvert.ucArray[1]=uConvert.ucArray[1]|(hexToDecimal(*inputStr++));
	if(ucDataType==1)
		return SUCCESS;


	uConvert.ucArray[2]=hexToDecimal(*inputStr++)<<4;
	uConvert.ucArray[2]=uConvert.ucArray[2]|(hexToDecimal(*inputStr++));

	uConvert.ucArray[3]=hexToDecimal(*inputStr++)<<4;
	uConvert.ucArray[3]=uConvert.ucArray[3]|(hexToDecimal(*inputStr++));

	return SUCCESS;
}

unsigned char hexToDecimal(unsigned char ucChar)
{
	 if (ucChar>='0' && ucChar<='9')
 		return ucChar-'0';
 	 if (ucChar>='A' && ucChar<='F')
 	 	return ucChar-'A'+10;
 	 if (ucChar>='a' && ucChar<='f')
 	 	return ucChar-'a'+10;
 	 return ucChar=0;        //return 0 if not hex value
}

unsigned char floatToArrayInHex(float fData,unsigned char ucSizeOfArray, unsigned char* pucArray)
{
	unsigned char *pulData;

	if(ucSizeOfArray < 4)
		return FAILURE;

	pulData = (unsigned char *)&fData;

	*pucArray++ = *pulData++;
	*pucArray++ = *pulData++;
	*pucArray++ = *pulData++;
	*pucArray = *pulData;

	return SUCCESS;
}
unsigned char hexToFloat(unsigned char* pucArray,float *pfNum)
{
	float *pfData;

	pfData = (float *)pucArray;
	*pfNum = *pfData;
	return SUCCESS;
}


UINT8 isStringsEqual(UINT8* pusStr1,UINT8* pusStr2)
{
	UINT8 ucResult;
	UINT32 ulStr1Length,ulStr2Length,ulStrCounter;
	ucResult = getStrLength(pusStr1,&ulStr1Length);
	ucResult = getStrLength(pusStr2,&ulStr2Length);
	
	if((ulStr1Length==0 || ulStr2Length==0)|| (ulStr1Length!=ulStr2Length) )
	{
		return FAILURE;	
	}
	
	for(ulStrCounter=0;ulStrCounter<ulStr1Length;ulStrCounter++)
	{
		if(*pusStr1++!=*pusStr2++)
			return FAILURE;
	}
	return SUCCESS;
	
}

void fillBufferWithValue(UINT8* pucValue, UINT16 uiBufferSize, UINT8 ucValue)
{
	while(uiBufferSize)
	{
		*pucValue++=ucValue;
		uiBufferSize--;
	}
}


unsigned char floatToASCIIHexStr(float fData,unsigned char ucLengthOfString, unsigned char* pucStr)
{
	unsigned char pucHexData[4] = {'0'};
	int ucCntr;
	unsigned char ucNum,ucTempNo;

	if(ucLengthOfString < 13)
		return FAILURE;

	floatToArrayInHex(fData,ucLengthOfString,pucHexData); // convert float to hex byte array

	// convert hex byte array to hex ascii string and null terminate the string
	for(ucCntr = 3 ; ucCntr >= 0; ucCntr--)
	{
		ucNum = pucHexData[ucCntr];
		ucTempNo = ucNum & 0xF0;
		ucTempNo = ucNum>>4;
		if(ucTempNo <= 9)
			ucTempNo = ucTempNo+0x30;
		else
			ucTempNo = ucTempNo+0x37;
		*pucStr++ = ucTempNo;

		ucTempNo = ucNum & 0x0F;
		if(ucTempNo <= 9)
			ucTempNo = ucTempNo+0x30;
		else
			ucTempNo = ucTempNo+0x37;
		*pucStr++ = ucTempNo;

		*pucStr++ = ' ';
	}

	*pucStr = '\0';
	return SUCCESS;
}

UINT8 floatHexToHexBytes(F32 fNumber,UINT8* pucOutBufferF)
{
	union 
	{
		struct
		{
			F32 fnumber;
		}st;
		UINT8 ucArray[4];
	}sNumber;

	sNumber.st.fnumber=fNumber;
	
	hexToAsciiHexByte(sNumber.ucArray[0],pucOutBufferF);
	pucOutBufferF=pucOutBufferF+2;
	hexToAsciiHexByte(sNumber.ucArray[1],pucOutBufferF);
	pucOutBufferF=pucOutBufferF+2;
	hexToAsciiHexByte(sNumber.ucArray[2],pucOutBufferF);
	pucOutBufferF=pucOutBufferF+2;
	hexToAsciiHexByte(sNumber.ucArray[3],pucOutBufferF);
	return SUCCESS;
}

UINT8 hexToAsciiHexByte(UINT8 ucInchar, UINT8* pucOutBuffer)	// convert the hex value to assic hex, ex: 0xB2 ->  'B' and '2' as output
{
	UINT8 ucUpperNibble,ucLowerNibble;

	ucUpperNibble=ucInchar & 0xF0;
	ucUpperNibble=ucUpperNibble>>4;
	ucLowerNibble=ucInchar & 0x0F;

	*pucOutBuffer=nibbleToAscii(ucUpperNibble);
	pucOutBuffer++;		// go to next location in buffer
	*pucOutBuffer=nibbleToAscii(ucLowerNibble);

	return SUCCESS;
}
unsigned char nibbleToAscii(unsigned char ucNibble)			// which function will convert input to
{

	if(ucNibble<10)
		return (ucNibble+'0');
	else if(ucNibble<16)
		return (ucNibble+'A'-10);
	else
		return 0;

}


UINT16 convAsciiIntToInt (unsigned char * pucStr,unsigned char ucNoOfDigits)
{
	UINT16 uiTempValue=0;
	UINT16 uiMulFactor=1;
	UINT8  ucCntr;
	
	for(ucCntr=0;ucCntr<(ucNoOfDigits-1);ucCntr++)
	{
		uiMulFactor=uiMulFactor*10;
	}
	
	for(ucCntr=0;ucCntr<(ucNoOfDigits);ucCntr++)
	{
		uiTempValue=uiTempValue+((*pucStr-0x30) * uiMulFactor);
		pucStr++;
		uiMulFactor=uiMulFactor/10;
	}
	return uiTempValue;
}

UINT8 intHexToHexBytes(UINT16 uiNumber,UINT8* pucOutBufferF)
{
	union
	{
		UINT16 uinumber;
		UINT8 ucArray[2];
	}sNumber;

	sNumber.uinumber=uiNumber;

	hexToAsciiHexByte(sNumber.ucArray[0],pucOutBufferF);
	pucOutBufferF=pucOutBufferF+2;
	hexToAsciiHexByte(sNumber.ucArray[1],pucOutBufferF);
	return SUCCESS;
}

UINT8 getNoOfDigits(UINT32 ulNumber)
{
	if(ulNumber>999999999)
		return 10;
	else if(ulNumber>99999999)
		return 9;
	else if(ulNumber>9999999)
		return 8;
	else if(ulNumber>999999)
		return 7;
	else if(ulNumber>99999)
		return 6;
	else if(ulNumber>9999)
		return 5;
	else if(ulNumber>999)
		return 4;
	else if(ulNumber>99)
		return 3;
	else if(ulNumber>9)
		return 2;
		
	return 1;
}