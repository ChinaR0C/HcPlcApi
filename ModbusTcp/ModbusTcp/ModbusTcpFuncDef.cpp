#include "StdAfx.h"
#include "ModbusTcpFuncDef.h"
#include "ModbusTcpGlobals.h"
#include <stdio.h>
#include <Winsock2.h>
#include "Resource.h"

// ModbusTcpFuncDef.cpp : implementation file
//
/////////////////////////////////////////////////////////////////////
//
//功能  ：	
//函数	：	
//条件	：	
//作者	：	
//时间	：	
//修改		
//时间	：	
//////////////////////////////////////////////////////////////////////


DWORD g_uiFrameSn = 0;
socket_data	sock[MAX_LINK];
#define MAX_FILESIZE			90000000				//日志表最大尺寸
int   g_nCnt = 0;

/******************************************************************************
 1.函数名称         :WriteFilterOfRead(int nport,int node,BYTE uOperType,BYTE *pBuffer,int address,int Count) 
 2.参    数 		: 
 3.返 回 值       	:	
 4.功能描述  		: 接收数据处理
 5.注意事项         : 
******************************************************************************/
int WriteFilterOfRead(int nport,int node,BYTE uOperType,BYTE *pBuffer,int address,int Count)
{
	
	//AppLogOut(_T("进入读元件组合函数"));

	WORD wRegNum=0;
	WORD wPackLen = 0;
	int i=0;

	pBuffer[0] = (BYTE)(g_uiFrameSn>>8);
	pBuffer[1] = (BYTE)g_uiFrameSn;
	g_uiFrameSn++;

	pBuffer[2] = 0;
	pBuffer[3] = 0;

	switch(uOperType)
	{
	case ModbusCmd_Read_Coil_01:
	case ModbusCmd_Read_Coil_02:
		{
			BYTE *tmp = pBuffer+6;
			*tmp++ = node;	
			*tmp++ = uOperType;			
			*tmp++ = HIBYTE(address);    
			*tmp++ = LOBYTE(address);
			*tmp++ = HIBYTE(Count);	
			*tmp++ = LOBYTE(Count);
			wPackLen = 1+5;
			pBuffer[4] = (BYTE)(wPackLen>>8);
			pBuffer[5] = (BYTE)wPackLen;

			sock[nport].wWriteLeg=wPackLen+6;
			sock[nport].wReadLeg=((Count+7)>>3)  + 3 + 6;

		}
		break;
	case ModbusCmd_Read_Regs_03:
	case ModbusCmd_Read_Regs_04:
		{
			BYTE *tmp = pBuffer+6;
			*tmp++ = node;		
			*tmp++ = uOperType;			
			*tmp++ = HIBYTE(address);    
			*tmp++ = LOBYTE(address);
			*tmp++ = HIBYTE(Count);	
			*tmp++ = LOBYTE(Count);
			wPackLen = 1+5;
			pBuffer[4] = (BYTE)(wPackLen>>8);
			pBuffer[5] = (BYTE)wPackLen;

			sock[nport].wWriteLeg= wPackLen+6;
			sock[nport].wReadLeg = Count*2  + 3 + 6;

		}
		break;
	default:
		{
			sock[nport].wWriteLeg=0;
			sock[nport].wReadLeg=0;
		}
		break;
	}

	return TRUE;
}

/******************************************************************************
 1.函数名称         :WriteFilterOfWrite(int nport,int node,BYTE uOperType,BYTE *pBuffer,int value,int address)
 2.参    数 		: 
 3.返 回 值       	:	
 4.功能描述  		: 接收数据处理
 5.注意事项         : 
******************************************************************************/
int WriteFilterOfWrite(int nport,int node,BYTE uOperType,BYTE *pBuffer,int value,int address)
{

	//AppLogOut(_T("进入写单个元件组合函数"));
	
	WORD wRegNum=0;
	WORD wPackLen = 0;
	int i=0;

	pBuffer[0] = (BYTE)(g_uiFrameSn>>8);
	pBuffer[1] = (BYTE)g_uiFrameSn;
	g_uiFrameSn++;

	pBuffer[2] = 0;
	pBuffer[3] = 0;

	switch(uOperType)
	{
	case ModbusCmd_Write_Coil:
		{   
			BYTE *tmp = pBuffer+6;
			*tmp++ = node;
			*tmp++ = uOperType;
			*tmp++ = HIBYTE(address);
			*tmp++ = LOBYTE(address);

			WORD wData = 0;
			wData = (value && 1) == 1 ? 0xFF00 : 0;
			*tmp++ = HIBYTE(wData);
			*tmp++ = LOBYTE(wData);

			wPackLen = 1+5;
			pBuffer[4] = (BYTE)(wPackLen>>8);
			pBuffer[5] = (BYTE)wPackLen;

			sock[nport].wWriteLeg=wPackLen+6;
			sock[nport].wReadLeg=6 + 6;

		}
		break;
	case ModbusCmd_Write_Regs:
		{
			BYTE *tmp = pBuffer+6;
			*tmp++ = node;
			*tmp++ = uOperType;
			*tmp++ = HIBYTE(address);
			*tmp++ = LOBYTE(address);

			WORD wData = value;
			*tmp++ = HIBYTE(wData);
			*tmp++ = LOBYTE(wData);

			wPackLen = 1+5;
			pBuffer[4] = (BYTE)(wPackLen>>8);
			pBuffer[5] = (BYTE)wPackLen;

			sock[nport].wWriteLeg=wPackLen+6;
			sock[nport].wReadLeg=6 + 6;

		}
		break;
	default:
		{
			sock[nport].wWriteLeg=0;
			sock[nport].wReadLeg=0;
		}
		break;
	}

	return TRUE;
}

/******************************************************************************
 1.函数名称         :WriteFilterOfMutlWrite(int nport,int node,BYTE uOperType,BYTE *pBuffer,int value,int address)
 2.参    数 		: 
 3.返 回 值       	:	
 4.功能描述  		: 接收数据处理
 5.注意事项         : 
******************************************************************************/
int WriteFilterOfMutlWrite(int nport,int node,BYTE uOperType,BYTE *pBuffer,WORD* TxdBuffer,int address,int Count)
{

	//AppLogOut(_T("进入写多个元件组合函数"));

	WORD wRegNum=0;
	WORD wPackLen = 0;
	int i=0;

	pBuffer[0] = (BYTE)(g_uiFrameSn>>8);
	pBuffer[1] = (BYTE)g_uiFrameSn;
	g_uiFrameSn++;

	pBuffer[2] = 0;
	pBuffer[3] = 0;

	switch(uOperType)
	{
	case ModbusCmd_Write_MutlCoils:
		{
			BYTE *tmp = pBuffer+6;

			*tmp++ = node;
			*tmp++ = uOperType;
			*tmp++ = HIBYTE(address);
			*tmp++ = LOBYTE(address);

			*tmp++ = HIBYTE(Count);
			*tmp++ = LOBYTE(Count);
			*tmp++ = (BYTE)((Count+7)>>3);

			BYTE uData=0;
			if((BYTE)((Count+7)>>3) < 2)
				*tmp++ = LOBYTE(*TxdBuffer);
			else
			{
				//for(i=0;i<(((BYTE)((Count+7)>>3))/2);i++)
				//{
				//	*tmp++ = LOBYTE(*(TxdBuffer + i));
				//	*tmp++ = HIBYTE(*(TxdBuffer + i));
				//}
				//if((((BYTE)((Count+7)>>3))%2) != 0)
				//	*tmp++ = LOBYTE(*TxdBuffer+i);

				unsigned char* pData = (unsigned char*)TxdBuffer;	
				int nByteCont = (Count+7)>>3;
				for(i=0;i<nByteCont;i++)
				{
					*tmp++ = (*(pData + i));
				}
			}

			wPackLen = 1+6+(BYTE)((Count+7)>>3);
			pBuffer[4] = (BYTE)(wPackLen>>8);
			pBuffer[5] = (BYTE)wPackLen;

			sock[nport].wWriteLeg=wPackLen+6;
			sock[nport].wReadLeg=6 + 6;
		} 
		break;
	case ModbusCmd_Write_MutlRegs:
		{
			BYTE *tmp = pBuffer+6;
			*tmp++ = node;
			*tmp++ = uOperType;
			*tmp++ = HIBYTE(address);
			*tmp++ = LOBYTE(address);

			*tmp++ = HIBYTE(Count);
			*tmp++ = LOBYTE(Count);
			*tmp++ = (BYTE)(Count*2);

			for(i=0; i<(Count*2); i+=2)  
			{
				*tmp++ = HIBYTE(*(TxdBuffer + i/2));
				*tmp++ = LOBYTE(*(TxdBuffer + i/2));
			}

			wPackLen = 1+6+(BYTE)(Count*2);
			pBuffer[4] = (BYTE)(wPackLen>>8);
			pBuffer[5] = (BYTE)wPackLen;

			sock[nport].wWriteLeg=wPackLen+6;
			sock[nport].wReadLeg=6 + 6;
		}
		break;
	default:
		{
			sock[nport].wWriteLeg=0;
			sock[nport].wReadLeg=0;
		}
		break;
	}

// 	AppLogOut(_T("离开写多个元件组合函数"));
// 	CString strInfo;
// 	strInfo.Format(_T("发送数据长度为%d，接收数据长度为%d"),sock[nport].wWriteLeg,sock[nport].wReadLeg);
// 	AppLogOut(strInfo);
	return TRUE;
}
// BOOL Connect(int nport, int IpPort, DWORD IpAddress)
// {
// 	sock[nport].IpAddress = IpAddress;
// 	sock[nport].IpPort    = IpPort;
// 
// 	struct sockaddr_in ServerAddr;
// 	memset(&ServerAddr, 0, sizeof(ServerAddr));
// 
// 	ServerAddr.sin_family = AF_INET;
// 	ServerAddr.sin_port   = htons(IpPort);
// 	ServerAddr.sin_addr.s_addr = htonl((LOBYTE(IpAddress)<<24) | (LOBYTE(IpAddress>>8)<<16)
// 		| (LOBYTE(IpAddress>>16)<<8) | LOBYTE(IpAddress>>24) );
// 
// 	struct timeval tm;
// 	fd_set set;
// 	unsigned long ul = 1;
// 
// 	//将socket设为非阻塞模式
// 	ioctlsocket(sock[nport].m_slaSocket, FIONBIO, (unsigned long*)&ul);
// 
// 	if (connect(sock[nport].m_slaSocket,(LPSOCKADDR)&ServerAddr,sizeof(SOCKADDR)) == SOCKET_ERROR)
// 	{
// 		tm.tv_sec   = 5;  //设置连接超时为5s
// 		tm.tv_usec  = 0;
// 		FD_ZERO(&set);
// 		FD_SET(sock[nport].m_slaSocket, &set);
// 
// 		//连接失败则关闭
// 		if(select(sock[nport].m_slaSocket, NULL, &set, NULL, &tm) <= 0)
// 		{
// 			//getsockopt(m_sockClient, SOL_SOCKET, SO_ERROR, &error, (socklen_t *)&len);
// 			/*m_bTcpFlag = FALSE;*/
// 			mbtcpClose(nport);
// 			return FALSE;
// 		} 
// 
// 	}
// 
// 	//创建连接后，将Socket改为阻塞模式
// 	ul = 0;
// 	ioctlsocket(sock[nport].m_slaSocket, FIONBIO, &ul); 
// 
// 
// 
// 	return TRUE;
// 	// 	if(SOCKET_ERROR != connect(sock[nport].m_slaSocket, (struct sockaddr *)&ServerAddr, sizeof(ServerAddr)))
// 	// 	{
// 	// 		return TRUE;
// 	// 	}
// 
// }

BOOL CheckData(BYTE* pSendData,BYTE* pRecData)
{
	WORD sendNO,recNO;

	sendNO = *(WORD*)pSendData;
	recNO = *(WORD*)pRecData;

	if (sendNO != recNO)
	{
		return FALSE;
	}

	return TRUE;
}

void WriteErrorInfo(ERRORTYPE errorType,
					BYTE *pSendBuffer,
					int nSendLen,
					BYTE*pRcvBuffer/* = NULL*/,
					int nRcvLen/* = 0*/,
					int nErrorCode /*= 0*/)
{
	CString strInfo;
	switch(errorType)
	{
	case ERROR_SEND:
		{
			//保存线程号
			DWORD dwID = GetCurrentThreadId();
			CString strNote;
			strNote.Format(IDS_CURRENT_THREAD_ID,dwID);
			AppLogOut(strNote);

			strInfo.LoadString(IDS_SEND_FAILED);
			AppLogOut(strInfo);

			strInfo.LoadString(IDS_SEND_DATA);

			WriteMultiData(strInfo,pSendBuffer,nSendLen);
		}
		
		break;
	case ERROR_RECV:
		{
			strInfo.LoadString(IDS_SEND_DATA);
			WriteMultiData(strInfo,pSendBuffer,nSendLen);
			strInfo.Format(IDS_RECV_CMD_RETURN_VALUE,nErrorCode);
			AppLogOut(strInfo);
		}
	case ERROR_CHECK:
		{
			//保存线程号
			DWORD dwID = GetCurrentThreadId();
			CString strNote;
			strNote.Format(IDS_CURRENT_THREAD_ID,dwID);
			AppLogOut(strNote);

			strNote.LoadString(IDS_CHECK_FAILED);
			AppLogOut(strNote);

			strInfo.LoadString(IDS_SEND_DATA);
			/*strInfo =_T("发送数据为:");*/
			WriteMultiData(strInfo,pSendBuffer,nSendLen);

			strInfo.LoadString(IDS_RECV_DATA);
			//strInfo =_T("接收数据为:");		
			WriteMultiData(strInfo,pRcvBuffer,nRcvLen);
		}		
		break;
	case ERROR_CONNET:
		{
			DWORD dwError = GetLastError();
			CString strNote;
			strNote.Format(_T("Connect Failed, GetLastError = %X"),dwError);
			AppLogOut(strNote);
		}		
		break;
	default:
		break;
	}
}

void  WriteMultiData(CString strNote,BYTE* pDataBuffer,int nDataLen)
{
	CString strInfo;

	strInfo = strNote;

	for (int i=0;i<nDataLen;i++)
	{
		CString strData;
		strData.Format(_T("%x-"),*(pDataBuffer+i));
		strInfo += strData;
	}

	AppLogOut(strInfo);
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