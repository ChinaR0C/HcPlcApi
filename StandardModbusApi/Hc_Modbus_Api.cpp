#include "stdafx.h"
#include "Hc_Modbus_Api.h"
#include "ModbusTcpAPI.h"

#include<math.h>
#include<stdio.h>

extern HINSTANCE g_hResource;


BOOL  g_bIsStarted = FALSE;


//将以BYTE为单位的位元件数组，合并为以bit为单位的位元件数据
BOOL Byte2Bit(BYTE* pSrcData, BYTE* pDesData, int nCount)
{
	int nBitIndex = 0;
	*pDesData = 0;
	for (int i=0;i<nCount;i++)
	{
		if (nBitIndex >= 8)
		{
			nBitIndex = 0;
			pDesData++;
			*pDesData = 0;	//清零
		}

		if (*pSrcData == 1)
		{
			*pDesData |= 1 << nBitIndex;
		}

		pSrcData++;
		nBitIndex++;
	}

	return TRUE;
}


 /******************************************************************************
 函  数  名  称：BOOL FileWriteline(CString &filename,CStringW &msg)
 函  数  功  能：向文件filename末尾写入一行指定的内容（CStringW）
 函  数  参  数：filename为所要写入的文件，msg为所要写入的内容
 返    回    值：函数成功，返回TRUE,失败返回FALSE
 *******************************************************************************/
 BOOL FileWriteline(CString& filename,CString& msg)
 {
 	CStdioFile m_TextFile;
 	if(!m_TextFile.Open(filename,CFile::modeCreate|CFile::modeNoTruncate|CFile::modeWrite))
 		return FALSE;
 	
 	int nLen = m_TextFile.GetLength();
 	if (nLen >90000000)
 	{	
 		m_TextFile.Close();
		m_TextFile.Remove(filename);

		if(!m_TextFile.Open(filename,CFile::modeCreate|CFile::modeNoTruncate|CFile::modeWrite))
			return FALSE;
 	}
 
 	m_TextFile.SeekToEnd();   
 	int ansiCount=WideCharToMultiByte(CP_ACP,0,msg,-1,NULL,0,NULL,NULL);
 	char * pTempChar=(char*)malloc(ansiCount*sizeof(char));//申请空间
 	memset(pTempChar,0,ansiCount);
 	WideCharToMultiByte(CP_ACP,0,msg,-1,pTempChar,ansiCount,NULL,NULL);//转换字符
 	m_TextFile.Write(pTempChar,strlen(pTempChar));
 	m_TextFile.Write("\n",1);
 	free(pTempChar);
 	m_TextFile.Close();
 	return TRUE;
 }
 void AppLogOut(CString strNote)
 {
 	CFile f;
 	CString strFileName;

	TCHAR buffer[256] = {0};
	GetModuleFileName(NULL, buffer, 256);
	CString strPath = buffer;
	int nIndex = strPath.ReverseFind('\\');
	strPath = strPath.Mid(0, nIndex);	
	strPath += _T("\\Api.log");	
	strFileName = strPath;
 	
  	CString szTm ;
 	CTime Time;
 	Time = CTime::GetCurrentTime();
	
	LARGE_INTEGER g_nTDelta;
	QueryPerformanceCounter(&g_nTDelta);
	int nMTime = g_nTDelta.QuadPart;
	szTm.Format(_T("\n%d-%d-%d %d:%d:%d:%d:%d"),Time.GetYear(),Time.GetMonth(),Time.GetDay(),
 				Time.GetHour(),Time.GetMinute(),Time.GetSecond(),nMTime/1000,nMTime%1000);
 
 	FileWriteline(strFileName,szTm);	
 	FileWriteline(strFileName,strNote); 	
 }
 

int ParamReadSoftElemData(int* pData,BYTE* pReturnData,int nCount)
{
	int nOffset = 7;
	BYTE byteMode = *((BYTE*)pData+nOffset);
	nOffset++;
	BYTE byteLen = *((BYTE*)pData+nOffset);
	nOffset++;
	int j = 0;
	switch(byteMode)
	{
	case 0x01://读线圈
		{
			int nIndex = 0;
			for (int i=0;i<nCount;i++)
			{
				BYTE byData = *((BYTE*)pData+nOffset);

				*(pReturnData++) = (byData>>nIndex++)&0x1;
				if (nIndex>=8)
				{
					nIndex = 0;
					nOffset++;	
				}		
			}
		}
		break;
	case 0x02:
		break;
	case 0x03: //读保持寄存器
		for (int i=0;i<byteLen;i=i+2)
		{
			WORD wData = *(WORD*)((BYTE*)pData+nOffset);
			int nData = htons(wData);

			*((WORD*)pReturnData+j) = htons(wData);
			j++;
			nOffset = nOffset+2;
		}
		break;
	case 0x04:
		break;
	default:
		break;
	}


	return byteLen;
}

BOOL IsOct(int num)
{
	CString str;
	str.Format(_T("%d"), num);

	int nLen(str.GetLength());

	for (int i=0; i<nLen; i++)
	{
		if (str.GetAt(i) < _T('0') || str.GetAt(i) > _T('7'))
		{
			return FALSE;
		}
	}

	return TRUE;
}




int Oct2Int(int nOctData)
{
	CString strOctData;
	strOctData.Format(_T("%d"),nOctData);
	int nLen = strOctData.GetLength();

	int nData = nOctData;

	int nRtnData = 0;
	double dBaseOct = 8;
	double dBaseInt = 10;

	for (double i = 1;i<=nLen;i++)
	{		
		nRtnData += (nData%10)*pow(dBaseOct,i-1);
		nData = nData/10;
	}

	return nRtnData;

}

//初始化网络
BOOL Init_ETH(DWORD IpAddr,int nNetId /*= 0*/,int IpPort/* = 502*/)
{	
	g_bIsStarted = TRUE;
	//建立的链接不能超过255个
	if(nNetId>255)
	{
		return FALSE;
	}

	int nResult = 0;

	nResult = mbtcpConnect(nNetId,IpPort,IpAddr);
	if (nResult == -1||nResult == 0)
	{
		nResult = 0;
	}

	return nResult;
}


//初始化网络
BOOL Init_ETH_String(char* pIpAddr,int nNetId,int IpPort)
{
	DWORD dwIp = 0;
	dwIp = inet_addr(pIpAddr); 

	return Init_ETH(dwIp, nNetId, IpPort);
}

//设置超时时间
 BOOL Set_ETH_TimeOut(int nTime,int nNetId /*= 0*/)
 {
	 int nResult = mbtcpSetTimeout(nNetId,nTime);
	 return nResult;
 }


//设置延时时间
 BOOL Set_ETH_Delay(int nTime,int nNetId /*= 0*/)
 {
	 int nResult = mbtcpSetDelay(nNetId,nTime);
	 return nResult;
 }

 BOOL IS_ETH_Online(int nNetId = 0)
{
	int pBuffer[255];
	int nRevLen = 0;
	int nResult = 0;
	nResult = mbtcpfcn01(nNetId, 255, 0, 1,pBuffer,&nRevLen);
	
	if(nRevLen == 0 || nRevLen == -1)
	{
		//AfxMessageBox(IDS_CONNECT_ERROR);
		return FALSE;

	}
	return TRUE;
}

/***************************************************
 Fun:退出网络
 Input:nNetId 表示退出网络链接的ID号
 Output
 ***************************************************/

 BOOL Exit_ETH(int nNetId /*= 0*/)
 {
	 g_bIsStarted = FALSE;
	 int nResult = mbtcpClose(nNetId);

	 if (!nResult)
	 {
		  return FALSE;
	 }

	 return TRUE;
 }

 int H3u_Write_Soft_Elem_Int16(SoftElemType eType,int nStartAddr,int nCount, short* pValue,int nNetId)
 {
	 return H3u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }
 int H3u_Write_Soft_Elem_Int32(SoftElemType eType,int nStartAddr,int nCount, long* pValue,int nNetId)
 {
	 if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	 {
		 return 0;
	 }
	 int nLen = g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType * nCount;
	 //BYTE* pByte = (BYTE*)pValue;
	 //for(int i=0; i<nLen; i+=4)
	 //{
		// unsigned short tmp;
		// memcpy(&tmp,pByte+i,2);
		// memcpy(pByte+i,pByte+i+2,2);
		// memcpy(pByte+i+2,&tmp,2);
	 //}
	 return H3u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }

 int H3u_Write_Soft_Elem_UInt16(SoftElemType eType,int nStartAddr,int nCount, unsigned short* pValue,int nNetId)
 {
	 return H3u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }
 int H3u_Write_Soft_Elem_UInt32(SoftElemType eType,int nStartAddr,int nCount, unsigned long* pValue,int nNetId)
 {
	 if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	 {
		 return 0;
	 }

	 return H3u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }
 int H3u_Write_Soft_Elem_Float(SoftElemType eType,int nStartAddr,int nCount,float* pValue,int nNetId)
 {
	 if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	 {
		 return 0;
	 }

	 return H3u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }

 int H5u_Write_Soft_Elem_Int16(SoftElemType eType,int nStartAddr,int nCount, short* pValue,int nNetId)
 {
	 return H5u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }
 int H5u_Write_Soft_Elem_Int32(SoftElemType eType,int nStartAddr,int nCount, long* pValue,int nNetId)
 {
	 if (0==g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrType)
	 {
		 return 0;
	 }
	 int nLen = g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrType * nCount;
	 return H5u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }

 int H5u_Write_Soft_Elem_UInt16(SoftElemType eType,int nStartAddr,int nCount, unsigned short* pValue,int nNetId)
 {
	 return H5u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }
 int H5u_Write_Soft_Elem_UInt32(SoftElemType eType,int nStartAddr,int nCount, unsigned long* pValue,int nNetId)
 {
	 if (0==g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrType)
	 {
		 return 0;
	 }

	 return H5u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }
 int H5u_Write_Soft_Elem_Float(SoftElemType eType,int nStartAddr,int nCount,float* pValue,int nNetId)
 {
	 if (0==g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrType)
	 {
		 return 0;
	 }

	 return H5u_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
 }
int H3u_Write_Soft_Elem(SoftElemType eType,int nStartAddr,int nCount,BYTE* pValue,int nNetId)
{	
	if(!g_bIsStarted)
	{
		return 0;
	}

	if (eType<REGI_H3U_Y)
	{
		return 0;
	}

	if (eType==REGI_H3U_X
		||eType==REGI_H3U_Y)
	{
		if(!IsOct(nStartAddr)) return 0;
		nStartAddr = Oct2Int(nStartAddr);
	}

	if (nStartAddr+nCount>g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrStart+g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrLen+1)
	{
		return 0;
	}

	int* pRevBuffer = new int[256];
	memset(pRevBuffer,0,256);
	int nRevLen = 0;
	int nResult = 0;

	//获得寄存器地址
	int nAddr = g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrPlc+(nStartAddr-g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrStart);	 
	if (REGI_H3U_CW2==eType)
	{
		if (nStartAddr<200||nStartAddr>255)
		{
			return 0;
		}
		nAddr = g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrPlc+(nStartAddr-g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrStart)*2;
		nCount = nCount*2;
	}	
	
	if (0!=g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		if (nCount == 1)
		{
			//WORD wValue = (WORD)*(pValue);
			WORD wValue;
			memcpy(&wValue,pValue,2);

			nResult = mbtcpfcn06(nNetId, 255, nAddr, 1,wValue,pRevBuffer,&nRevLen);
		}
		else
		{
			//个数超长
			if (nCount>MODBUSTCP_WR_REG_MAX)
			{
				return 0;
			}	 	
			nResult = mbtcpfcn16(nNetId, 255, nAddr, nCount,(WORD*)pValue,pRevBuffer,&nRevLen);
		}
	}
	else if(0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		if (nCount == 1)
		{
			int nValue = *pValue;
			nResult = mbtcpfcn05(nNetId, 255, nAddr, 1,nValue,pRevBuffer,&nRevLen);
			TRACE(_T("\n nResult = mbtcpfcn05 %d"),nResult);
		}
		else
		{
			//个数超长
			if (nCount>MODBUSTCP_WR_COIL_MAX)
			{
				return 0;
			}

			int nBufLen = ((nCount + 15) / 16) * 2;	//保证缓冲区是完整的WORD
			
			BYTE* pBitsData = new BYTE[nBufLen];
			Byte2Bit(pValue, pBitsData, nCount);

			nResult = mbtcpfcn15(nNetId, 255, nAddr, nCount,(WORD*)pBitsData, pRevBuffer, &nRevLen);
			delete pBitsData;
		}
	}

	delete[] pRevBuffer;
	pRevBuffer = NULL;

	return nResult;
}


int H3u_Read_Soft_Elem_Int16(SoftElemType eType,int nStartAddr,int nCount,short* pValue,int nNetId)
{
	return H3u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);
}
int H3u_Read_Soft_Elem_Int32(SoftElemType eType,int nStartAddr,int nCount,long* pValue,int nNetId)
{
	if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}
	int nRet = H3u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);

	return nRet;
}
int H3u_Read_Soft_Elem_UInt16(SoftElemType eType,int nStartAddr,int nCount,unsigned short* pValue,int nNetId)
{
	return H3u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);
}
int H3u_Read_Soft_Elem_UInt32(SoftElemType eType,int nStartAddr,int nCount,unsigned long* pValue,int nNetId)
{
	if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}
	int nRet = H3u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);

	return nRet;
}
int H3u_Read_Soft_Elem_Float(SoftElemType eType,int nStartAddr,int nCount,float* pValue,int nNetId)
{
	if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}

	int nRet =  H3u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);

	return nRet;
}
int H5u_Read_Soft_Elem_Int16(SoftElemType eType,int nStartAddr,int nCount,short* pValue,int nNetId)
{
	return H5u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);
}
int H5u_Read_Soft_Elem_Int32(SoftElemType eType,int nStartAddr,int nCount,long* pValue,int nNetId)
{
	if (0==g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrType)
	{
		return 0;
	}
	int nRet = H5u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);

	return nRet;
}

int H5u_Read_Soft_Elem_UInt16(SoftElemType eType,int nStartAddr,int nCount,unsigned short* pValue,int nNetId)
{
	return H5u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);
}
int H5u_Read_Soft_Elem_UInt32(SoftElemType eType,int nStartAddr,int nCount,unsigned long* pValue,int nNetId)
{
	if (0==g_dwH5uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}
	int nRet = H5u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);

	return nRet;
}
int H5u_Read_Soft_Elem_Float(SoftElemType eType,int nStartAddr,int nCount,float* pValue,int nNetId)
{
	if (0==g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrType)
	{
		return 0;
	}

	int nRet =  H5u_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);

	return nRet;
}
int H3u_Read_Soft_Elem(SoftElemType eType,int nStartAddr,int nCount,BYTE* pValue,int nNetId)
{
	if(!g_bIsStarted)
	{
		return 0;
	}

	if (eType<ELEM_Y)
	{
		return 0;
	}

	if (eType==REGI_H3U_X
		||eType==REGI_H3U_Y)
	{
		if(!IsOct(nStartAddr)) return 0;
		nStartAddr = Oct2Int(nStartAddr);
	}
	if (nStartAddr+nCount>g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrStart+g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrLen+1)//判断元器件地址有没有超过最大值
	{
		return 0;
	}

	int nAddr= 0;
	nAddr = g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrPlc+(nStartAddr-g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrStart);	//确定地址 	
	if (REGI_H3U_CW2==eType)
	{
		if (nStartAddr<200||nStartAddr>255)
		{
			return 0;
		}
		nAddr = g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrPlc+(nStartAddr-g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrStart)*2;
		nCount = nCount*2;
	}

	int pBuffer[4096];
	int nRevLen = -1;
	int nResult = 0;

	if (  eType == REGI_H3U_TW
		||eType == REGI_H3U_CW
		||eType == REGI_H3U_DW
		||eType == REGI_H3U_CW2
		||eType == REGI_H3U_SD
		||eType == REGI_H3U_R
		)
	{
		//个数超长
		if (nCount>MODBUSTCP_RD_REG_MAX)
		{
			return 0;
		}

		nResult = mbtcpfcn03(nNetId, 255, nAddr, nCount,pBuffer,&nRevLen);
		if(nRevLen == -1|| nRevLen == 0)
		{	
			nResult = 0;	
		}
		else
		{
			ParamReadSoftElemData(pBuffer,pValue,nCount);
		}
	}
	else
	{
		//个数超长
		if (nCount>MODBUSTCP_RD_COIL_MAX)
		{
			return 0;
		}
		nResult = mbtcpfcn01(nNetId, 255, nAddr, nCount,pBuffer,&nRevLen);
		if(nRevLen == -1|| nRevLen == 0)
		{	
			nResult = 0;
		}
		else
		{
			ParamReadSoftElemData(pBuffer,pValue,nCount);
		}		
	}

	return nResult;
}



int Am600_Write_Soft_Elem_Int16(SoftElemType eType,int nStartAddr,int nCount, short* pValue,int nNetId)
{
	return Am600_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
}
int Am600_Write_Soft_Elem_Int32(SoftElemType eType,int nStartAddr,int nCount, long* pValue,int nNetId)
{
	if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}
	return Am600_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
}

int Am600_Write_Soft_Elem_UInt16(SoftElemType eType,int nStartAddr,int nCount, unsigned short* pValue,int nNetId)
{
	return Am600_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
}
int Am600_Write_Soft_Elem_UInt32(SoftElemType eType,int nStartAddr,int nCount, unsigned long* pValue,int nNetId)
{
	if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}

	return Am600_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
}
int Am600_Write_Soft_Elem_Float(SoftElemType eType,int nStartAddr,int nCount,float* pValue,int nNetId)
{
	if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}

	return Am600_Write_Soft_Elem(eType,nStartAddr,nCount,(BYTE*)pValue,nNetId);
}

int Am600_Write_Soft_Elem(SoftElemType eType,int nStartAddr,int nCount,BYTE* pValue,int nNetId)
{
	if(!g_bIsStarted)
	{
		return 0;
	}

	if (eType>ELEM_MW)
	{
		return 0;
	}

	int* pRevBuffer = new int[256];
	memset(pRevBuffer,0,256);
	int nRevLen = 0;
	int nResult = 0;

	if (eType==ELEM_QX)
	{
		if ((nStartAddr/10*8+nStartAddr%10+nCount-1)>65535)
		{
			return 0;
		}
		if (nCount>MODBUSTCP_WR_COIL_MAX)
		{
			return 0;
		}
		if((nStartAddr%10>7))return 0;
	}
	else if (eType==ELEM_MW)
	{
		//地址检查
		if (nStartAddr+nCount-1>65535)
		{
			return 0;
		}

		if (nCount>MODBUSTCP_WR_REG_MAX)
		{
			return 0;
		}
	}

	//获得寄存器地址
	int nAddr = nStartAddr;	 

	if (eType == ELEM_MW)
	{
		if (nCount == 1)
		{
			WORD wValue;
			memcpy(&wValue,pValue,2);

			nResult = mbtcpfcn06(nNetId, 255, nAddr, 1,wValue,pRevBuffer,&nRevLen);
		}
		else
		{	 	
			nResult = mbtcpfcn16(nNetId, 255, nAddr, nCount,(WORD*)pValue,pRevBuffer,&nRevLen);
		}
	}
	else if(eType == ELEM_QX)
	{
		//am600 的QX400.1的地址编码为400*8+1
		nAddr =  nStartAddr/10*8+nStartAddr%10;

		if (nCount == 1)
		{
			int nValue = *pValue;
			nResult = mbtcpfcn05(nNetId, 255, nAddr, 1, nValue, pRevBuffer, &nRevLen);
		}
		else
		{
			int nBufLen = ((nCount + 15) / 16) * 2;	//保证缓冲区是完整的WORD

			BYTE* pBitsData = new BYTE[nBufLen];
			Byte2Bit(pValue, pBitsData, nCount);

			nResult = mbtcpfcn15(nNetId, 255, nAddr, nCount,(WORD*)pBitsData, pRevBuffer, &nRevLen);
			delete pBitsData;
		}
	}

	delete[] pRevBuffer;
	pRevBuffer = NULL;

	return nResult;
}

int Am600_Read_Soft_Elem_Int16(SoftElemType eType,int nStartAddr,int nCount,short* pValue,int nNetId)
{
	return Am600_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);
}
int Am600_Read_Soft_Elem_Int32(SoftElemType eType,int nStartAddr,int nCount,long* pValue,int nNetId)
{
	if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}
	int nRet = Am600_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);

	return nRet;
}
int Am600_Read_Soft_Elem_UInt16(SoftElemType eType,int nStartAddr,int nCount,unsigned short* pValue,int nNetId)
{
	return Am600_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);
}
int Am600_Read_Soft_Elem_UInt32(SoftElemType eType,int nStartAddr,int nCount,unsigned long* pValue,int nNetId)
{
	if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}
	int nRet = Am600_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);

	return nRet;
}

int Am600_Read_Soft_Elem_Float(SoftElemType eType,int nStartAddr,int nCount,float* pValue,int nNetId)
{
	if (0==g_dwH3uReadAddr[eType-REGI_H3U_Y].dwAddrType)
	{
		return 0;
	}

	int nRet =  Am600_Read_Soft_Elem(eType,nStartAddr,nCount, (BYTE*)pValue,nNetId);

	return nRet;
}

int Am600_Read_Soft_Elem(SoftElemType eType,int nStartAddr,int nCount,BYTE* pValue,int nNetId)
{
	if(!g_bIsStarted)
	{
		return 0;
	}

	if (eType>ELEM_MW)
	{
		return 0;
	}

	int nAddr= 0;
	nAddr = nStartAddr;

	int pBuffer[4096];
	int nRevLen = -1;
	int nResult = 0;

	if (eType==ELEM_QX)
	{
		if ((nStartAddr/10*8+nStartAddr%10+nCount-1)>65535)
		{
			return 0;
		}
		if (nCount>MODBUSTCP_RD_COIL_MAX)
		{
			return 0;
		}
		if((nStartAddr%10>7))return 0;
	}
	else if (eType==ELEM_MW)
	{
		if (nCount>MODBUSTCP_RD_REG_MAX)
		{
			return 0;
		}
	}


	if (eType == ELEM_MW)
	{
		nResult = mbtcpfcn03(nNetId, 255, nAddr, nCount,pBuffer,&nRevLen);
		if(nRevLen == -1|| nRevLen == 0)
		{	
			nResult = 0;	
		}
		else
		{
			ParamReadSoftElemData(pBuffer,pValue,nCount);
		}
	}
	else
	{
		nAddr =  nStartAddr/10*8+nStartAddr%10;
		nResult = mbtcpfcn01(nNetId, 255, nAddr, nCount,pBuffer,&nRevLen);
		if(nRevLen == -1|| nRevLen == 0)
		{	
			nResult = 0;
		}
		else
		{
			ParamReadSoftElemData(pBuffer,pValue,nCount);
		}		
	}

	return nResult;
}
/**********************************************************************************************
函数功能：解析批量读取软元件配置返回数据
参数说明：pRegInfo 软元件信息缓存
          pRcvBuffer 数据缓存 数据结构为完整的modbusTCP结构
		  nElemCnt 软元件个数
		  nByteCnt 位元件个数
		  nWordCnt 字元件个数
返回：    正确：返回数据个数 错误：数据格式错误返回0，协议错误返回错误码，
***********************************************************************************************/
int ParamReadBatchRegData(BatchRegInfo* pBatRegInfo,BYTE* pRcvBuffer,int nElemCnt,int nByteCnt,int nWordCnt)
{
	//数据块标识
	WORD wFlag = *((WORD*)(pRcvBuffer + 8));

	if (wFlag != 0x4452)
	{
		return 0;
	}

	//分别获取字元件、位元件和双字元件起始地址
	BYTE* pByteData;
	BYTE* pWordData;
	BYTE* pDwordData;

	if (nByteCnt == 0)
	{
		pByteData = pRcvBuffer+14;
		pWordData = pRcvBuffer + 14 ;
		pDwordData = pRcvBuffer+ 14+ nWordCnt*2;
	}
	else
	{
		pByteData = pRcvBuffer+14;
		pWordData = pRcvBuffer + 14 + nByteCnt/8 + 1;
		pDwordData = pRcvBuffer+ 14 + nByteCnt/8 + 1 + nWordCnt*2;
	}

	//解析数据
	int nByteIndex,nByteOffset,nWordOffset,nDWordOffset;
	nByteIndex = 0;
	nByteOffset = 0;
	nWordOffset = 0;
	nDWordOffset = 0;

	for (int i = 0;i<nElemCnt;i++)
	{
		BatchRegInfo* pRegInfo = pBatRegInfo + i;;

		if (pRegInfo->enElemType == BAT_H3U_X ||pRegInfo->enElemType == BAT_H3U_Y ||
			pRegInfo->enElemType == BAT_H3U_S ||pRegInfo->enElemType == BAT_H3U_M ||
			pRegInfo->enElemType == BAT_H3U_TB||pRegInfo->enElemType == BAT_H3U_CB||
			pRegInfo->enElemType == BAT_H3U_SM )
		{

			if (nByteOffset == 8)
			{
				nByteIndex++;
				nByteOffset = 0;
			}

			pRegInfo->nValue = (pByteData[nByteIndex]>>nByteOffset)&0x01;

			nByteOffset++;

		}
		else if (pRegInfo->enElemType == BAT_H3U_TW ||pRegInfo->enElemType == BAT_H3U_CW ||
			pRegInfo->enElemType == BAT_H3U_DW || pRegInfo->enElemType == BAT_H3U_SD ||
			pRegInfo->enElemType == BAT_H3U_R )
		{

			WORD wValue =  *((WORD*)pWordData + nWordOffset);
			pRegInfo->nValue = htons(wValue);

			nWordOffset++;
		}
		else
		{
			WORD wLValue,wHValue;

			wLValue = 0;
			wHValue = 0;

			wLValue = *((WORD*)pDwordData + nDWordOffset);
			nDWordOffset++;
			wHValue = *((WORD*)pDwordData + nDWordOffset);
			nDWordOffset++;

			DWORD dwValue =  (htons(wHValue))<<16 ;
			dwValue += htons(wLValue);

			pRegInfo->nValue = dwValue;
		}
	}

	return nElemCnt;

}
int H3U_Set_Batch_Reg_Info(BatchRegInfo* pRegBuffer,int nCnt,int nNetId /*= 0*/)
{
	if(!g_bIsStarted )
	{
		return 0;
	}

	if (nCnt == 0 || nCnt>80)
	{
		return 0;
	}

	int nByteCnt = 0;  //位元件个数
	int nWordCnt = 0;  //字元件个数
	int nDwordCnt = 0; //双字元件个数
  
	WORD* pByteAddr = new WORD[100];
	WORD* pWordAddr = new WORD[100];
	WORD* pDWordAddr = new WORD[100];
	
	//获取位元件、字元件双字元件的地址和个数
	for (int i = 0;i<nCnt;i++)
	{
		BatchRegInfo regInfo = pRegBuffer[i];

		if (regInfo.enElemType == BAT_H3U_X ||regInfo.enElemType == BAT_H3U_Y ||
			regInfo.enElemType == BAT_H3U_S ||regInfo.enElemType == BAT_H3U_M ||
			regInfo.enElemType == BAT_H3U_TB||regInfo.enElemType == BAT_H3U_CB||
			regInfo.enElemType == BAT_H3U_SM )
		{
			pByteAddr[nByteCnt] = g_dwH3uReadAddr[regInfo.enElemType].dwAddrPlc + regInfo.nAddr ;
			nByteCnt++;

		}
		else if (regInfo.enElemType == BAT_H3U_TW ||regInfo.enElemType == BAT_H3U_CW ||
				 regInfo.enElemType == BAT_H3U_DW || regInfo.enElemType == BAT_H3U_SD||
				 regInfo.enElemType == BAT_H3U_R )
		{
			pWordAddr[nWordCnt] = g_dwH3uReadAddr[regInfo.enElemType].dwAddrPlc + regInfo.nAddr ;
			nWordCnt++;
		}
		else
		{
			pDWordAddr[nDwordCnt] = g_dwH3uReadAddr[regInfo.enElemType].dwAddrPlc + regInfo.nAddr ;
			nDwordCnt++;
			pDWordAddr[nDwordCnt] = g_dwH3uReadAddr[regInfo.enElemType].dwAddrPlc + regInfo.nAddr +1 ;
			nDwordCnt++;
		}

	}

	//地址缓存区
	WORD* pAddrBuffer = new WORD[nByteCnt + nWordCnt + nDwordCnt];

	memcpy(pAddrBuffer,pByteAddr,nByteCnt*2);
	memcpy(pAddrBuffer+ nByteCnt,pWordAddr,nWordCnt*2);
	memcpy(pAddrBuffer+ nByteCnt + nWordCnt,pDWordAddr,nDwordCnt*2);
	
	
	//接收数据缓存区
	int nRxdLen = 0;
	if (nByteCnt == 0)
	{
		nRxdLen = 14 + nWordCnt*2 + nDwordCnt*2;
	}
	else
	{
		nRxdLen = 14 + nByteCnt/8 + 1 + nWordCnt*2 + nDwordCnt*2;
	}
	
	BYTE * pRxdBuffer = new BYTE[nRxdLen];
	
	int nRet = 0;
	nRet = BatchSetReadRegCfg(nNetId,nByteCnt, nWordCnt + nDwordCnt ,pAddrBuffer,(int*)pRxdBuffer);

	delete pByteAddr;
	delete pWordAddr ;
	delete pDWordAddr;
	delete pAddrBuffer;
	

	//无返回数据
	if (nRet == 0)
	{
		return 0;
	}
	
	if (pRxdBuffer[7] != 0x60)
	{
		if (pRxdBuffer[7] == 0x60 + 0x80)
		{
			return pRxdBuffer[8];
		}

		return 0;
	}

	nRet = ParamReadBatchRegData(pRegBuffer,pRxdBuffer,nCnt,nByteCnt,nWordCnt);

	delete pRxdBuffer;

	return nRet;



	
}
int H3U_Read_Batch_Reg_Info(BatchRegInfo* pRegBuffer,int nCnt,int nNetId/* = 0*/)
{
	
	if(!g_bIsStarted )
	{
		return 0;
	}

	if (nCnt == 0 || nCnt>80)
	{
		return 0;
	}

	int nByteCnt = 0;
	int nWordCnt = 0;
	int nDwordCnt = 0;

	//获取各类元件的个数
	for (int i = 0;i<nCnt;i++)
	{
		BatchRegInfo regInfo = pRegBuffer[i];

		//分为位元件、字元件和双字元件
		if (regInfo.enElemType == BAT_H3U_X ||regInfo.enElemType == BAT_H3U_Y ||
			regInfo.enElemType == BAT_H3U_S ||regInfo.enElemType == BAT_H3U_M ||
			regInfo.enElemType == BAT_H3U_TB||regInfo.enElemType == BAT_H3U_CB||
			regInfo.enElemType == BAT_H3U_SM )
		{
			nByteCnt++;

		}
		else if (regInfo.enElemType == BAT_H3U_TW || regInfo.enElemType == BAT_H3U_CW ||
				 regInfo.enElemType == BAT_H3U_DW || regInfo.enElemType == BAT_H3U_SD ||
				 regInfo.enElemType == BAT_H3U_R )
		{
			nWordCnt++;
		}
		else
		{			
			nDwordCnt += 2;		
		}

	}


	//计算接收数据长度
	int nRcvLen = 0;
	if (nByteCnt == 0)
	{
		nRcvLen = 14 + nWordCnt*2 + nDwordCnt*2;
	}
	else
	{
		nRcvLen = 14 + nByteCnt/8 + 1 + nWordCnt*2 + nDwordCnt*2;
	}

	BYTE * pRxdBuffer = new BYTE[nRcvLen];
	
	int nRet = 0;
	nRet = BatchReadReg(nNetId,nRcvLen,(int*)pRxdBuffer);


	//无返回数据
	if (nRet == 0)
	{
		return 0;
	}

	//返回功能码错误
	if (pRxdBuffer[7] != 0x61)
	{
		if (pRxdBuffer[7] == 0x61 + 0x80)
		{
			return pRxdBuffer[8];
		}

		return 0;
	}

	nRet = ParamReadBatchRegData(pRegBuffer,pRxdBuffer,nCnt,nByteCnt,nWordCnt);

	delete pRxdBuffer;

	return nRet;

	
}

int H5U_Set_Batch_Reg_Info(BatchRegInfo* pRegBuffer,int nCnt,int nNetId /*= 0*/)
{
	if(!g_bIsStarted )
	{
		return 0;
	}

	if (nCnt == 0 || nCnt>80)
	{
		return 0;
	}

	int nByteCnt = 0;  //位元件个数
	int nWordCnt = 0;  //字元件个数
	int nDwordCnt = 0; //双字元件个数
  
	WORD* pByteAddr = new WORD[100];
	WORD* pWordAddr = new WORD[100];
	WORD* pDWordAddr = new WORD[100];
	
	//获取位元件、字元件双字元件的地址和个数
	for (int i = 0;i<nCnt;i++)
	{
		BatchRegInfo regInfo = pRegBuffer[i];

		if (regInfo.enElemType == BAT_H5U_X ||regInfo.enElemType == BAT_H5U_Y ||
			regInfo.enElemType == BAT_H5U_S ||regInfo.enElemType == BAT_H5U_M ||
			regInfo.enElemType == BAT_H5U_B )
		{
			pByteAddr[nByteCnt] = g_dwH5uReadAddr[regInfo.enElemType-BAT_H5U_Y].dwAddrPlc + regInfo.nAddr ;
			nByteCnt++;
		}
		else 
		{
			pWordAddr[nWordCnt] = g_dwH5uReadAddr[regInfo.enElemType-BAT_H5U_Y].dwAddrPlc + regInfo.nAddr ;
			nWordCnt++;
		}
	}

	//地址缓存区
	WORD* pAddrBuffer = new WORD[nByteCnt + nWordCnt + nDwordCnt];

	memcpy(pAddrBuffer,pByteAddr,nByteCnt*2);
	memcpy(pAddrBuffer+ nByteCnt,pWordAddr,nWordCnt*2);
	memcpy(pAddrBuffer+ nByteCnt + nWordCnt,pDWordAddr,nDwordCnt*2);
	
	
	//接收数据缓存区
	int nRxdLen = 0;
	if (nByteCnt == 0)
	{
		nRxdLen = 14 + nWordCnt*2 + nDwordCnt*2;
	}
	else
	{
		nRxdLen = 14 + nByteCnt/8 + 1 + nWordCnt*2 + nDwordCnt*2;
	}
	
	BYTE * pRxdBuffer = new BYTE[nRxdLen];
	
	int nRet = 0;
	nRet = BatchSetReadRegCfg(nNetId,nByteCnt, nWordCnt + nDwordCnt ,pAddrBuffer,(int*)pRxdBuffer);

	delete pByteAddr;
	delete pWordAddr ;
	delete pDWordAddr;
	delete pAddrBuffer;
	

	//无返回数据
	if (nRet == 0)
	{
		return 0;
	}
	
	if (pRxdBuffer[7] != 0x60)
	{
		if (pRxdBuffer[7] == 0x60 + 0x80)
		{
			return pRxdBuffer[8];
		}

		return 0;
	}

	nRet = ParamReadBatchRegData(pRegBuffer,pRxdBuffer,nCnt,nByteCnt,nWordCnt);

	delete pRxdBuffer;

	return nRet;	
}
int H5U_Read_Batch_Reg_Info(BatchRegInfo* pRegBuffer,int nCnt,int nNetId/* = 0*/)
{
	
	if(!g_bIsStarted )
	{
		return 0;
	}

	if (nCnt == 0 || nCnt>80)
	{
		return 0;
	}

	int nByteCnt = 0;
	int nWordCnt = 0;
	int nDwordCnt = 0;

	//获取各类元件的个数
	for (int i = 0;i<nCnt;i++)
	{
		BatchRegInfo regInfo = pRegBuffer[i];

		//分为位元件、字元件和双字元件
		if (regInfo.enElemType == BAT_H5U_X ||regInfo.enElemType == BAT_H5U_Y ||
			regInfo.enElemType == BAT_H5U_S ||regInfo.enElemType == BAT_H5U_M ||
			regInfo.enElemType == BAT_H5U_B)
		{
			nByteCnt++;

		}
		else 
		{
			nWordCnt++;
		}
	}


	//计算接收数据长度
	int nRcvLen = 0;
	if (nByteCnt == 0)
	{
		nRcvLen = 14 + nWordCnt*2 + nDwordCnt*2;
	}
	else
	{
		nRcvLen = 14 + nByteCnt/8 + 1 + nWordCnt*2 + nDwordCnt*2;
	}

	BYTE * pRxdBuffer = new BYTE[nRcvLen];
	
	int nRet = 0;
	nRet = BatchReadReg(nNetId,nRcvLen,(int*)pRxdBuffer);


	//无返回数据
	if (nRet == 0)
	{
		return 0;
	}

	//返回功能码错误
	if (pRxdBuffer[7] != 0x61)
	{
		if (pRxdBuffer[7] == 0x61 + 0x80)
		{
			return pRxdBuffer[8];
		}

		return 0;
	}

	nRet = ParamReadBatchRegData(pRegBuffer,pRxdBuffer,nCnt,nByteCnt,nWordCnt);

	delete pRxdBuffer;

	return nRet;
}
int H5u_Read_Soft_Elem(SoftElemType eType,int nStartAddr,int nCount,BYTE* pValue,int nNetId)
{
	if(!g_bIsStarted)
	{
		return ER_NOT_CONNECT;//未连接
	}

	if (eType<REGI_H5U_Y)
	{
		return ER_ELEM_TYPE_WRONG;//元件类型错误
	}

	if (eType==REGI_H5U_X
		||eType==REGI_H5U_Y)
	{
		if(!IsOct(nStartAddr)) return 0;
		nStartAddr = Oct2Int(nStartAddr);
	}
	if (nStartAddr+nCount>g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrStart+g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrLen+1)//判断元器件地址有没有超过最大值
	{
		return ER_ELEM_ADDR_OVER;//元件地址超过最大值
	}

	int nAddr= 0;
	nAddr = g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrPlc+(nStartAddr-g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrStart);	//确定地址 	
	int pBuffer[4096];
	int nRevLen = -1;
	int nResult = 0;

	if (  eType == REGI_H5U_D||eType == REGI_H5U_R)
	{
		//个数超长
		if (nCount>MODBUSTCP_RD_REG_MAX)
		{
			return ER_ELEM_COUNT_OVER;//元件个数超限
		}

		nResult = mbtcpfcn03(nNetId, 255, nAddr, nCount,pBuffer,&nRevLen);
		if(nRevLen == -1|| nRevLen == 0)
		{	
			nResult = ER_COMM_EXCEPT;//通讯异常	
		}
		else
		{
			ParamReadSoftElemData(pBuffer,pValue,nCount);
		}
	}
	else
	{
		//个数超长
		if (nCount>MODBUSTCP_RD_COIL_MAX)
		{
			return ER_ELEM_COUNT_OVER;
		}
		nResult = mbtcpfcn01(nNetId, 255, nAddr, nCount,pBuffer,&nRevLen);
		if(nRevLen == -1|| nRevLen == 0)
		{	
			nResult = ER_COMM_EXCEPT;
		}
		else
		{
			ParamReadSoftElemData(pBuffer,pValue,nCount);
		}		
	}

	return nResult;
}
int H5u_Write_Soft_Elem(SoftElemType eType,int nStartAddr,int nCount,BYTE* pValue,int nNetId)
{	
	if(!g_bIsStarted)
	{
		return ER_NOT_CONNECT;
	}

	if (eType<REGI_H5U_Y)
	{
		return ER_ELEM_TYPE_WRONG;
	}

	if (eType==REGI_H5U_X
		||eType==REGI_H5U_Y)
	{
		if(!IsOct(nStartAddr)) return 0;
		nStartAddr = Oct2Int(nStartAddr);
	}

	if (nStartAddr+nCount>g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrStart+g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrLen+1)
	{
		return ER_ELEM_ADDR_OVER;
	}

	int* pRevBuffer = new int[256];
	memset(pRevBuffer,0,256);
	int nRevLen = 0;
	int nResult = 0;

	//获得寄存器地址
	int nAddr = g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrPlc+(nStartAddr-g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrStart);	 
	
	if (0!=g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrType)
	{
		if (nCount == 1)
		{
			//WORD wValue = (WORD)*(pValue);
			WORD wValue;
			memcpy(&wValue,pValue,2);

			nResult = mbtcpfcn06(nNetId, 255, nAddr, 1,wValue,pRevBuffer,&nRevLen);
		}
		else
		{
			//个数超长
			if (nCount>MODBUSTCP_WR_REG_MAX)
			{
				return ER_ELEM_COUNT_OVER;
			}	 	
			nResult = mbtcpfcn16(nNetId, 255, nAddr, nCount,(WORD*)pValue,pRevBuffer,&nRevLen);
		}
	}
	else if(0==g_dwH5uReadAddr[eType-REGI_H5U_Y].dwAddrType)
	{
		if (nCount == 1)
		{
			int nValue = *pValue;
			nResult = mbtcpfcn05(nNetId, 255, nAddr, 1,nValue,pRevBuffer,&nRevLen);
			TRACE(_T("\n nResult = mbtcpfcn05 %d"),nResult);
		}
		else
		{
			//个数超长
			if (nCount>MODBUSTCP_WR_COIL_MAX)
			{
				return ER_ELEM_COUNT_OVER;
			}

			int nBufLen = ((nCount + 15) / 16) * 2;	//保证缓冲区是完整的WORD
			
			BYTE* pBitsData = new BYTE[nBufLen];
			Byte2Bit(pValue, pBitsData, nCount);

			nResult = mbtcpfcn15(nNetId, 255, nAddr, nCount,(WORD*)pBitsData, pRevBuffer, &nRevLen);
			delete pBitsData;
		}
	}

	delete[] pRevBuffer;
	pRevBuffer = NULL;

	return nResult;
}
int H5u_Read_Device_Block(SoftElemType eType,int nStartAddr,int nCount,BYTE* pValue,int nNetId)
{
	int nOrderNum,nLastOrder,nMaxCount;//发送指令次数和最后一次读取的个数,每次最大读取个数
	int nResult=0;
	int nPos=MODBUSTCP_RD_COIL_MAX;
	if (  eType == REGI_H5U_D||eType == REGI_H5U_R)
	{
		if (nCount<=MODBUSTCP_RD_REG_MAX)
		{
			return H5u_Read_Soft_Elem(eType,nStartAddr,nCount,pValue,nNetId);
		}
		else
		{
			nPos=MODBUSTCP_RD_REG_MAX*2;
			nOrderNum = nCount/MODBUSTCP_RD_REG_MAX;
			nLastOrder = nCount%MODBUSTCP_RD_REG_MAX;
			nMaxCount=MODBUSTCP_RD_REG_MAX;
		}
	}
	else
	{
		if (nCount<=MODBUSTCP_RD_COIL_MAX)
		{
			return H5u_Read_Soft_Elem(eType,nStartAddr,nCount,pValue,nNetId);
		}
		else
		{
			nPos=MODBUSTCP_RD_COIL_MAX;
			nOrderNum = nCount/MODBUSTCP_RD_COIL_MAX;
			nLastOrder = nCount%MODBUSTCP_RD_COIL_MAX;
			nMaxCount=MODBUSTCP_RD_COIL_MAX;
		}
	}
	
	BYTE* pBuf=pValue;
	for (int i=0;i<nOrderNum;i++)
	{
		for (int Re=0;Re<3;Re++)
		{
			nResult=H5u_Read_Soft_Elem(eType,nStartAddr,nMaxCount,pValue,nNetId);
			if (1==nResult)
			{
				break;
			}
		}
		if (1!=nResult)
		{
			return nResult;
		}
		nStartAddr=nStartAddr+nMaxCount;
		pValue+=nPos;
	}
	if (nLastOrder>0)
	{
		for (int Re=0;Re<3;Re++)
		{
			nResult=H5u_Read_Soft_Elem(eType,nStartAddr,nLastOrder,pValue,nNetId);
			if (1==nResult)
			{
				break;
			}
		}
		if (1!=nResult)
		{
			return nResult;
		}
	}
	pValue=pBuf;
	return 1;
}

int H5u_Write_Device_Block(SoftElemType eType,int nStartAddr,int nCount,BYTE* pValue,int nNetId)
{
	int nOrderNum,nLastOrder,nMaxCount;//发送指令次数和最后一次读取的个数,每次最大读取个数
	int nResult=0;
	int nPos=MODBUSTCP_WR_COIL_MAX;
	if (  eType == REGI_H5U_D||eType == REGI_H5U_R)
	{
		if (nCount<=MODBUSTCP_WR_REG_MAX)
		{
			return H5u_Write_Soft_Elem(eType,nStartAddr,nCount,pValue,nNetId);
		}
		else
		{
			nPos=MODBUSTCP_WR_REG_MAX*2;
			nOrderNum = nCount/MODBUSTCP_WR_REG_MAX;
			nLastOrder = nCount%MODBUSTCP_WR_REG_MAX;
			nMaxCount=MODBUSTCP_WR_REG_MAX;
		}
	}
	else
	{
		if (nCount<=MODBUSTCP_WR_COIL_MAX)
		{
			return H5u_Write_Soft_Elem(eType,nStartAddr,nCount,pValue,nNetId);
		}
		else
		{
			nPos=MODBUSTCP_WR_COIL_MAX;
			nOrderNum = nCount/MODBUSTCP_WR_COIL_MAX;
			nLastOrder = nCount%MODBUSTCP_WR_COIL_MAX;
			nMaxCount=MODBUSTCP_WR_COIL_MAX;
		}
	}

	BYTE* pBuf=pValue;
	for (int i=0;i<nOrderNum;i++)
	{
		for (int Re=0;Re<3;Re++)//设置3次重发
		{
			nResult=H5u_Write_Soft_Elem(eType,nStartAddr,nMaxCount,pValue,nNetId);
			if (1==nResult)
			{
				break;
			}
		}
		if (1!=nResult)
		{
			return nResult;
		}
		nStartAddr=nStartAddr+nMaxCount;
		pValue+=nPos;
	}
	if (nLastOrder>0)
	{
		for (int Re=0;Re<3;Re++)
		{
			nResult=H5u_Write_Soft_Elem(eType,nStartAddr,nLastOrder,pValue,nNetId);
			if (1==nResult)
			{
				break;
			}
		}
		if (1!=nResult)
		{
			return nResult;
		}
	}
	pValue=pBuf;
	return 1;
}