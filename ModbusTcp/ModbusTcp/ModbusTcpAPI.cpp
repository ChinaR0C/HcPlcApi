/*#define  DLL_API  extern "C" _declspec(dllexport)*/
#include "stdafx.h"
#include <stdio.h>
#include <Winsock2.h>
#include "ModbusTcpAPI.h"
#include "ModbusTcpFuncDef.h"
#include "ModbusTcpApiEx.h"
#include "Resource.h"
#include "ModbusTcp.h"
#include "include.h"



unsigned char pWrBuffer[1024];
unsigned char pRdBuffer[1024];
//BOOL  g_bConnect = FALSE;
BOOL  g_bFinish[MAX_LINK]  = {TRUE};//用于标记函数是否完成离开临界区
CRITICAL_SECTION g_SectionArray[MAX_LINK];
CRITICAL_SECTION g_Section;


/******************************************************************************
1.函数名称         : startTcp() 
2.参    数 		: 
3.返 回 值       	:	
4.功能描述  		: 接收数据处理
5.注意事项         : 
******************************************************************************/
int  startTcp()
{
	WORD wVersionRequested;
	WSADATA wsaData;
	int err;

	wVersionRequested = MAKEWORD(1,1);

	err = WSAStartup(wVersionRequested,&wsaData);
	if (err != 0)
	{
		return FALSE;
	}

	if (LOBYTE(wsaData.wVersion)!=1 ||
		HIBYTE(wsaData.wVersion)!=1)
	{
		WSACleanup();
		return FALSE;
	}

	for (int i=0;i<MAX_LINK;i++)
	{
		sock[i].m_slaSocket = INVALID_SOCKET;
		sock[i].TimeOut = TCP_DEFUL_TIME_OUT;
		g_bFinish[i] = TRUE;
	}

	g_uiFrameSn = 0;


	//初始化临界区
	for (int i=0;i<MAX_LINK;i++)
	{
		InitializeCriticalSection(&g_SectionArray[i]);
	}
	InitializeCriticalSection(&g_Section);

	return TRUE;
}

/******************************************************************************
1.函数名称    : stopTcp() 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  stopTcp()
{
	WSACleanup();

	//释放临界区
	for (int i=0;i<MAX_LINK;i++)
	{
		DeleteCriticalSection(&g_SectionArray[i]);
	}

	DeleteCriticalSection(&g_Section);
	return TRUE;
}

void SetKeepAlive(int nport, int IpPort, DWORD IpAddress)
{
	int bOptVal = TRUE;
	int bOptLen = sizeof(int);

	//设置详细的超时信息
	struct tcp_keepalive keepin;

	keepin.keepaliveinterval=10000;//10s 每10S发送1包探测报文，发5次没有回应，就断开 单位为ms win7默认发10次 
	keepin.keepalivetime=6000;//60s 超过60S没有数据，就发送探测包 单位为ms 这里其实是6s间隔
	keepin.onoff=1; // 是否开启keepalive 

	WSAIoctl(sock[nport].m_slaSocket,SIO_KEEPALIVE_VALS,&keepin,sizeof(keepin),NULL,0,(unsigned long *)&bOptVal,NULL,NULL);
}

BOOL InitSocket(int nport, int IpPort, DWORD IpAddress)
{
	if(sock[nport].m_slaSocket != -1)
	{
		closesocket(sock[nport].m_slaSocket);
		Sleep(1);

	}
	if ((sock[nport].m_slaSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP)) ==INVALID_SOCKET)
	{

		AfxMessageBox(_T("InitSocket Fail"));

		return FALSE;
	}

	if (INVALID_SOCKET != sock[nport].m_slaSocket)
	{

		int bOptVal = TRUE;
		int nNetTimeout = sock[nport].TimeOut;
		int bOptLen = sizeof(int);

		int iKeepAlive = -1;
		int iOptLen = sizeof(iKeepAlive);

		//if (setsockopt(sock[nport].m_slaSocket, SOL_SOCKET, SO_KEEPALIVE, (char*)&bOptVal, bOptLen) == 0)
		if (setsockopt(sock[nport].m_slaSocket, SOL_SOCKET, SO_SNDTIMEO, (char*)&nNetTimeout, bOptLen) == SOCKET_ERROR)
		{
			closesocket(sock[nport].m_slaSocket);
			sock[nport].m_slaSocket = INVALID_SOCKET;

			return FALSE;
			//SetKeepAlive(nport,IpPort,IpAddress);


		}
		//关闭Negle算法
		BOOL bNoDelay = TRUE;

		if (setsockopt(sock[nport].m_slaSocket, SOL_SOCKET, TCP_NODELAY, (char*)&bNoDelay, sizeof(BOOL)) == SOCKET_ERROR)
		{
			closesocket(sock[nport].m_slaSocket);
			sock[nport].m_slaSocket = INVALID_SOCKET;

			return FALSE;
			//SetKeepAlive(nport,IpPort,IpAddress);


		}

		//接收数据设置最大的超时时间
		struct timeval tv;

		if (sock[nport].DelayTime == 0)
		{
			tv.tv_sec = 1;
			tv.tv_usec = 0;
		} 
		else
		{
			tv.tv_sec = sock[nport].DelayTime/1000;
			tv.tv_usec = (sock[nport].DelayTime%1000)*1000;
		}
		//nNetTimeout = 1000;
		//if(setsockopt(sock[nport].m_slaSocket,SOL_SOCKET,SO_RCVTIMEO,(char*)&nNetTimeout,sizeof(int)) == SOCKET_ERROR)	
		if(setsockopt(sock[nport].m_slaSocket,SOL_SOCKET,SO_RCVTIMEO,(char *)&tv,sizeof(timeval)) == SOCKET_ERROR)	
		{
			closesocket(sock[nport].m_slaSocket);
			sock[nport].m_slaSocket = 0;

			return FALSE;
		}

		return TRUE;
	}
	return FALSE;
}

BOOL Connect(int nport, int IpPort, DWORD IpAddress)
{
	//设置IP地址
	sock[nport].IpAddress = IpAddress;
	sock[nport].IpPort    = IpPort;

	struct sockaddr_in ServerAddr;
	memset(&ServerAddr, 0, sizeof(ServerAddr));

	ServerAddr.sin_family = AF_INET;
	ServerAddr.sin_port   = htons(IpPort);
	ServerAddr.sin_addr.s_addr = htonl((LOBYTE(IpAddress)<<24) | (LOBYTE(IpAddress>>8)<<16)
		| (LOBYTE(IpAddress>>16)<<8) | LOBYTE(IpAddress>>24) );

	struct timeval tm;
	fd_set set;
	unsigned long ul = 1;

	//将socket设为阻塞模式
 	ioctlsocket(sock[nport].m_slaSocket, FIONBIO, (unsigned long*)&ul);

	if (connect(sock[nport].m_slaSocket,(LPSOCKADDR)&ServerAddr,sizeof(SOCKADDR)) == SOCKET_ERROR)
	{
		tm.tv_sec   = 1;  //设置连接超时为5s
		tm.tv_usec  = 0;//sock[nport].TimeOut
		FD_ZERO(&set);
		FD_SET(sock[nport].m_slaSocket, &set);

		//连接失败则关闭
		if(select(sock[nport].m_slaSocket, NULL, &set, NULL, &tm) <= 0)
		{
			mbtcpClose(nport);
			return FALSE;
		}
	}

	
	//创建连接后，将Socket改为阻塞模式
	ul = 0;
	ioctlsocket(sock[nport].m_slaSocket, FIONBIO, &ul); 

	CModbusTcpApiEx::_Instance(nport)->SetEnableLink(TRUE);

	return TRUE;
}

/******************************************************************************
1.函数名称    : mbtcpOpen() 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpOpen(int nport)
{
	int IpPort = sock[nport].IpPort;
	DWORD IpAddress = sock[nport].IpAddress;
	return mbtcpConnect(nport,IpPort,IpAddress);
}


int   StartApiExProcess(int nport, int IpPort, DWORD IpAddress, emPlcDeviceType emType)
{
	CModbusTcpApiEx* pModbusTcpApiEx  = CModbusTcpApiEx::_Instance(nport);
	if (NULL==pModbusTcpApiEx)
	{
		return FALSE;
	}
	pModbusTcpApiEx->SetPlcDeviceType(emType);
	if (PLC_DEVICE_H3U==emType)
	{
		pModbusTcpApiEx->SetAxisNum(MAX_AXIS_H3U);
	}
	pModbusTcpApiEx->SetNetIP(IpPort, IpAddress);
	pModbusTcpApiEx->StartProcess();

	pModbusTcpApiEx->ExConnect();

	return TRUE;
}


BOOL mbtcpConnectString(int nport, int IpPort, char* pIpAddr)
{
	DWORD dwIp = 0;
	dwIp = inet_addr(pIpAddr); 

	return mbtcpConnect(nport, IpPort, dwIp);
}


/******************************************************************************
1.函数名称    : mbtcpConnect() 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpConnect(int nport, int IpPort, DWORD IpAddress)
{
	if (nport>=(MAX_LINK-1))
	{
		TRACE("连接数超限，连接好不能超过大于等于255");
		return FALSE;
	}

	if (sock[nport].m_slaSocket != INVALID_SOCKET)
	{
		return FALSE;
	}


	for (int i=0;i<5;i++)
	{
		if (!InitSocket(nport,IpPort,IpAddress))
		{
			return FALSE;
		}

		if (!Connect(nport,IpPort,IpAddress))
		{
			//Sleep(500);
			TRACE("链接失败");
			WriteErrorInfo(ERROR_CONNET,NULL,0);
			if (i>=4)
			{
				return FALSE;
			}
		}	
		else
		{
			break;
		}
		Sleep(100);
	}


	return TRUE;	
}

/******************************************************************************
1.函数名称    : mbtcpClose() 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpClose(int nport)
{
	//if (!g_bFinish[nport])
	//{
	//	/*AfxMessageBox(_T("功能还未完成，无法关闭"));*/
	//	AfxMessageBox(IDS_CANT_CLOSE);
	//	return FALSE;
	//}


	CString str;
	str.Format(_T("mbtcpClose = %d"), GetLastError());
	AppLogOut(str);

	if (INVALID_SOCKET != sock[nport].m_slaSocket)
	{
		closesocket(sock[nport].m_slaSocket);
		sock[nport].m_slaSocket = INVALID_SOCKET;
	}

	//bool  g_bIsStoped = false;

	//for (int i=0;i<MAX_LINK;i++)
	//{
	//	if(INVALID_SOCKET != sock[i].m_slaSocket)
	//	{
	//		g_bIsStoped = true;
	//	}
	//}

	//g_bConnect = FALSE;

	//if(!g_bIsStoped)
	//{
	//	TRACE("关闭tcp");
	//	g_bIsStoped = FALSE;
	//}
	//

	CModbusTcpApiEx::_Instance(nport)->SetEnableLink(FALSE);

	return TRUE;
}

/******************************************************************************
1.函数名称    : mbtcpSetDelay() 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpSetDelay(int nport,int mtime)
{
	sock[nport].DelayTime = mtime;

	return TRUE;
}

/******************************************************************************
1.函数名称    : mbtcpSetTimeout(int nport,int mtime) 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpSetTimeout(int nport,int mtime)
{
	sock[nport].TimeOut = mtime;
	sock[nport+255].TimeOut = mtime;

	return TRUE;	
}

/******************************************************************************
1.函数名称    : mbtcpfcn01(int nport, int node, int address, int Count,int* RxdBuffer,int *RxdLength) 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpfcn01(int nport, int node, int address, int Count,int* RxdBuffer,int *RxdLength)
{
	if (INVALID_SOCKET==sock[nport].m_slaSocket)
	{
		if (!mbtcpOpen(nport))
		{
			return 0;
		}
	}

	DWORD	dwWrRet = 0;
	DWORD	dwRdRet = 0;

	BYTE pBuffer[263];
	BYTE uOperType = ModbusCmd_Read_Coil_01;

	EnterCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = FALSE;
	WriteFilterOfRead(nport,node,uOperType,pBuffer,address,Count);

	int nRet = DataExchange(nport,(const char *)pBuffer,RxdBuffer,RxdLength);
	LeaveCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = TRUE;
	return nRet;
}

/******************************************************************************
1.函数名称    : mbtcpfcn02(int nport, int node, int address, int Count,int* RxdBuffer,int *RxdLength) 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpfcn02(int nport, int node, int address, int Count,int* RxdBuffer,int *RxdLength)
{
	if (INVALID_SOCKET==sock[nport].m_slaSocket)
	{
		if (!mbtcpOpen(nport))
		{
			return 0;
		}
	}

	DWORD	dwWrRet = 0;
	DWORD	dwRdRet = 0;

	BYTE pBuffer[263];
	BYTE uOperType = ModbusCmd_Read_Coil_02;

	EnterCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = FALSE;
	WriteFilterOfRead(nport,node,uOperType,pBuffer,address,Count);

	int nRet = DataExchange(nport,(const char *)pBuffer,RxdBuffer,RxdLength);
	LeaveCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = TRUE;
	return nRet;
}

/******************************************************************************
1.函数名称    :  mbtcpfcn03(int nport, int node, int address, int Count,int* RxdBuffer,int *RxdLength) 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpfcn03(int nport, int node, int address, int Count,int* RxdBuffer,int *RxdLength)
{
	if (INVALID_SOCKET==sock[nport].m_slaSocket)
	{
		if (!mbtcpOpen(nport))
		{
			return 0;
		}
	}

	DWORD	dwWrRet = 0;
	DWORD	dwRdRet = 0;

	BYTE pBuffer[263];
	BYTE uOperType = ModbusCmd_Read_Regs_03;

	EnterCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = FALSE;
	WriteFilterOfRead(nport,node,uOperType,pBuffer,address,Count);

	int nRet = DataExchange(nport,(const char *)pBuffer,RxdBuffer,RxdLength);
	LeaveCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = TRUE;
	return nRet;
}

/******************************************************************************
1.函数名称    :  mbtcpfcn04(int nport, int node, int address, int Count,int* RxdBuffer,int *RxdLength) 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpfcn04(int nport, int node, int address, int Count,int* RxdBuffer,int *RxdLength)
{
	if (INVALID_SOCKET==sock[nport].m_slaSocket)
	{
		if (!mbtcpOpen(nport))
		{
			return 0;
		}
	}

	DWORD	dwWrRet = 0;
	DWORD	dwRdRet = 0;

	BYTE pBuffer[263];
	BYTE uOperType = ModbusCmd_Read_Regs_04;

	EnterCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = FALSE;
	WriteFilterOfRead(nport,node,uOperType,pBuffer,address,Count);

	int nRet = DataExchange(nport,(const char *)pBuffer,RxdBuffer,RxdLength);
	LeaveCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = TRUE;
	return nRet;
}

AddrTypeInfo* GetPlcDataFromLocalBuf(int wLinkId)
{
	//return NULL;
	if (INVALID_SOCKET==sock[wLinkId].m_slaSocket)
	{
		return NULL;
	}
	return CModbusTcpApiEx::_Instance(wLinkId)->GetLocalBuf();
}

AddrTypeInfo* GetPlcDataFromLocalBuf_Y(int wLinkId)
{
	//return NULL;
	if (INVALID_SOCKET==sock[wLinkId].m_slaSocket)
	{
		return NULL;
	}
	return CModbusTcpApiEx::_Instance(wLinkId)->GetLocalBuf_Y();
}

//void AddStarAxisCmd(int wLinkId, ModubsMultWriteData* pModubsMultWriteData)
//{
// CModbusTcpApiEx::_Instance(wLinkId)->AddStarAxisCmd(pModubsMultWriteData);
//}


/******************************************************************************
1.函数名称    :  mbtcpfcn05(int nport, int node, int address, int value) 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpfcn05(int nport, int node, int address, int Count,int value,int* RxdBuffer,int* RxdLength)
{
	if (INVALID_SOCKET==sock[nport].m_slaSocket)
	{
		if (!mbtcpOpen(nport))
		{
			AppLogOut(_T("!mbtcpOpen退出"));
			return 0;
		}
	}

	DWORD	dwWrRet = 0;
	DWORD	dwRdRet = 0;

	BYTE pBuffer[263];
	BYTE uOperType = ModbusCmd_Write_Coil;

	EnterCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = FALSE;
	WriteFilterOfWrite(nport,node,uOperType,pBuffer,value,address);

	int nRet = DataExchange(nport,(const char *)pBuffer,RxdBuffer,RxdLength);
	LeaveCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = TRUE;

	TRACE(_T("\n fcn05 return = %d"),nRet);
	return nRet;
}

/******************************************************************************
1.函数名称    :  mbtcpfcn06(int nport, int node, int address, int value) 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpfcn06(int nport, int node, int address, int Count,int value,int* RxdBuffer,int* RxdLength)
{
	if (INVALID_SOCKET==sock[nport].m_slaSocket)
	{
		if (!mbtcpOpen(nport))
		{
			return 0;
		}
	}

	DWORD	dwWrRet = 0;
	DWORD	dwRdRet = 0;

	BYTE pBuffer[263];
	BYTE uOperType = ModbusCmd_Write_Regs;

	EnterCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = FALSE;
	WriteFilterOfWrite(nport,node,uOperType,pBuffer,value,address);

	int nRet = DataExchange(nport,(const char *)pBuffer,RxdBuffer,RxdLength);
	LeaveCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = TRUE;
	return nRet;
}

/******************************************************************************
1.函数名称    :  mbtcpfcn15(int nport, int node, int address, int value) 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpfcn15(int nport, int node, int address, int Count,WORD* TxdBuffer,int* RxdBuffer,int* RxdLength)
{
	if (INVALID_SOCKET==sock[nport].m_slaSocket)
	{
		if (!mbtcpOpen(nport))
		{
			return 0;
		}
	}

	DWORD	dwWrRet = 0;
	DWORD	dwRdRet = 0;

	BYTE pBuffer[263];
	BYTE uOperType = ModbusCmd_Write_MutlCoils;

	EnterCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = FALSE;
	WriteFilterOfMutlWrite(nport,node,uOperType,pBuffer,TxdBuffer,address,Count);

	int nRet = DataExchange(nport,(const char *)pBuffer,RxdBuffer,RxdLength);
	LeaveCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = TRUE;
	return nRet;
}

/******************************************************************************
1.函数名称    :  mbtcpfcn15(int nport, int node, int address, int value) 
2.参    数    : 
3.返 回 值    :	
4.功能描述    : 
5.注意事项    : 
******************************************************************************/
int  mbtcpfcn16(int nport, int node, int address, int Count,WORD* TxdBuffer,int* RxdBuffer,int* RxdLength)
{
	if (INVALID_SOCKET==sock[nport].m_slaSocket)
	{
		if (!mbtcpOpen(nport))
		{
			return 0;
		}
	}

	DWORD	dwWrRet = 0;
	DWORD	dwRdRet = 0;

	BYTE pBuffer[263];
	BYTE uOperType = ModbusCmd_Write_MutlRegs;

	EnterCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = FALSE;
	WriteFilterOfMutlWrite(nport,node,uOperType,pBuffer,TxdBuffer,address,Count);

	int nRet = DataExchange(nport,(const char *)pBuffer,RxdBuffer,RxdLength);
	LeaveCriticalSection(&g_SectionArray[nport]);
	g_bFinish[nport] = TRUE;
	return nRet;
}


 /******************************************************************************
 1.功能描述    : 写运动指令
 2.参    数    : pValue：存储参数值的指针
				pAddr:存储参数值寄存器地址的指针
				wPramConst：参数个数
                wStarteBitAddr：运动启动位元件地址
 3.返 回 值    : TRUE--成功 FALSE--失败  
 4.注意事项    : 低16位在前，高16位在后
******************************************************************************/
 BOOL WriteMotionCmd(int* pPramValue,WORD* pAddr, WORD wPramConst, WORD wStarteBitAddr,int nNetId)
 {
	 BYTE pBuf[512];
	 BYTE pRecevBuf[16];

	 WORD uiFrameSn = g_uiFrameSn++;
	 pBuf[0] = (BYTE)(uiFrameSn>>8);
	 pBuf[1] = (BYTE)uiFrameSn;


	 pBuf[2] = 0;
	 pBuf[3] = 0;
	 WORD wLen = 0;

	 BYTE *tmp = pBuf+6;
	 //站号固定01
	 tmp[wLen++] = 1;
	 //功能码0x62
	 tmp[wLen++] = 0x62;
	 //数据块标识不需要补数据读上了，把标识设为FFFF
	 tmp[wLen++] = (BYTE)0xff;
	 tmp[wLen++] = (BYTE)0xff;

	 //线圈个数Nb
	 tmp[wLen++] = (BYTE) 0;
	 tmp[wLen++] = (BYTE) 1;
	 //寄存器个数
	 WORD wRegss = wPramConst*2;
	 tmp[wLen++] = (BYTE) (wRegss>>8);
	 tmp[wLen++] = (BYTE) (wRegss);

	 //位元件地址
	 tmp[wLen++] = (BYTE)(wStarteBitAddr>>8);
	 tmp[wLen++] = (BYTE)wStarteBitAddr;

	 //字元件地址
	 for(int i=0; i<wPramConst; i++)
	 {
		 WORD wAddr;
		 wAddr = pAddr[i];
		 tmp[wLen++] = (BYTE)( wAddr>>8);
		 tmp[wLen++] = (BYTE)wAddr;
		 wAddr = wAddr+1;
		 tmp[wLen++] = (BYTE)( wAddr>>8);
		 tmp[wLen++] = (BYTE)wAddr;
	 }

	 //元件状态
	 tmp[wLen++] =1;

	 //字元件值
	 for(int i=0; i<wPramConst; i++)
	 {
		 WORD wData_L;
		 DWORD dwValue;
		 memcpy(&dwValue,&pPramValue[i],4);
		 wData_L = LOWORD(dwValue);
		 tmp[wLen++] = (BYTE)( wData_L>>8);
		 tmp[wLen++] = (BYTE)wData_L;	
		 WORD wData_H;
		 wData_H = HIWORD(dwValue);
		 tmp[wLen++] = (BYTE)( wData_H>>8);
		 tmp[wLen++] = (BYTE)wData_H;
	 }	 

	 pBuf[4] = (BYTE)((wLen)>>8);
	 pBuf[5] = (BYTE)wLen;


	 sock[nNetId].wWriteLeg = wLen + 6;
	 sock[nNetId].wReadLeg = 11;
	 int nRxdLength = 11;
	 DWORD dwOldTickCount = GetTickCount();
	 BOOL bRet = DataExchange(nNetId, (const char*)pBuf, (int*) pRecevBuf, &nRxdLength);
	 TRACE(_T("\n%d"), GetTickCount()-dwOldTickCount);
	 return bRet;

 }
 /*******************************************************************************
 1.功能描述    : 批量写寄存器配置指令
 2.参    数    : nByteCnt：位元件个数
				 nWordCnt：字元件个数
				 pAddrBuffer:元件地址
				 pRxdBuffer：返回数据
 3.返 回 值    : 数据的长度 
 4.注意事项    : 低16位在前，高16位在后
 *********************************************************************************/
 int  BatchSetReadRegCfg(/*int nport, */int nNetId, int nByteCnt, int nWordCnt,WORD* pAddrBuffer,int* pRxdBuffer)
 {
	 if (INVALID_SOCKET==sock[nNetId].m_slaSocket)
	 {
		 if (!mbtcpOpen(nNetId))
		 {
			 return 0;
		 }
	 }

	 BYTE pBuf[512];

	  pBuf[0] = 0;
	  pBuf[1] = 0;

	  //协议标识符
	  pBuf[2] = 0;
	  pBuf[3] = 0;
	  WORD wLen = 0;

	  BYTE *tmp = pBuf+6;
	  //站号固定01
	  tmp[wLen++] = 1;
	  //功能码0x60
	  tmp[wLen++] = 0x60;
	  //数据块标识不需要补数据读上了，把标识设为FFFF
	  tmp[wLen++] = (BYTE)0x52; 
	  tmp[wLen++] = (BYTE)0x44;

	  //线圈个数Nb
	  tmp[wLen++] = (BYTE)(nByteCnt>>8);
	  tmp[wLen++] = (BYTE)(nByteCnt);
	  //寄存器个数
	 // WORD wRegss = wPramConst*2;
	  tmp[wLen++] = (BYTE) (nWordCnt>>8);
	  tmp[wLen++] = (BYTE) (nWordCnt);


	  for (int i= 0;i<nByteCnt + nWordCnt;i++)
	  {
		  WORD wAddr;
		  wAddr = pAddrBuffer[i];		 
		  tmp[wLen++] = (BYTE) (wAddr>>8);
		  tmp[wLen++] = (BYTE) (wAddr);

	  }

	  pBuf[4] = (BYTE)((wLen)>>8);
	  pBuf[5] = (BYTE)wLen;

	  sock[nNetId].wWriteLeg = wLen + 6;
	 
	  if (nByteCnt > 0)
	  {
		  sock[nNetId].wReadLeg = nByteCnt/8 + 1 + nWordCnt*2 + 14;
	  }
	  else
	  {
		sock[nNetId].wReadLeg =  nWordCnt*2 + 14;
	  }
	  
	  int nRxdLength = sock[nNetId].wReadLeg;

	  int nRet = DataExchange(nNetId, (const char*)pBuf,pRxdBuffer, &nRxdLength);

	  return nRet;
	
 }

int  BatchReadReg(int nNetId,int nRcvLen,int* pRxdBuffer)
{
	if (INVALID_SOCKET==sock[nNetId].m_slaSocket)
	{
		if (!mbtcpOpen(nNetId))
		{
			return 0;
		}
	}

	BYTE pBuf[512];

	pBuf[0] = 0;
	pBuf[1] = 0;

	//协议标识符
	pBuf[2] = 0;
	pBuf[3] = 0;
	WORD wLen = 0;

	BYTE *tmp = pBuf+6;
	//站号固定01
	tmp[wLen++] = 1;
	//功能码0x61
	tmp[wLen++] = 0x61;
	//数据块标识不需要补数据读上了，把标识设为FFFF
	tmp[wLen++] = (BYTE)0x52; 
	tmp[wLen++] = (BYTE)0x44;

	pBuf[4] = (BYTE)((wLen)>>8);
	pBuf[5] = (BYTE)wLen;

	sock[nNetId].wWriteLeg = wLen + 6;
	sock[nNetId].wReadLeg = nRcvLen;
	int nRxdLength = nRcvLen;

	int nRet = DataExchange(nNetId, (const char*)pBuf,pRxdBuffer, &nRxdLength);

	return nRet;
}
/******************************************************************************
1.函数名称         :DataExchange(int nport,const char* pBuffer,int* RxdBuffer,int* RxdLength)
2.参    数 		: 
3.返 回 值       	:	
4.功能描述  		: 数据交换处理
5.注意事项         : 
******************************************************************************/
int DataExchange(int nport,const char* pBuffer,int* RxdBuffer,int* RxdLength)
{
	EnterCriticalSection(&g_Section);
	g_nCnt++;
	
	TRACE("pBuffer[0]:%d pBuffer[1]:%d\n", pBuffer[0], pBuffer[1]);
	int iRet = 0;
	//发送超时为5ms
	for (int i = 0;i<2;i++)
	{
		iRet = send(sock[nport].m_slaSocket,(const char *)pBuffer, sock[nport].wWriteLeg, 0);

		if (iRet == -1)
		{
			mbtcpClose(nport);
			Sleep(TCP_DEFUL_TIME_OUT);
			AppLogOut(_T("\n send fail:1"));
			//mbtcpOpen(nport);
			continue;
		}
		else
		{
			//g_bConnect = TRUE;
			break;
		}
	}

	if (iRet== -1)
	{
		//g_bConnect = FALSE;
		g_nCnt--;
		WriteErrorInfo(ERROR_SEND,(BYTE*)pBuffer,sock[nport].wWriteLeg);
		LeaveCriticalSection(&g_Section);
		
		AppLogOut(_T("\n send fail:2"));
		return FALSE;
	}

	int nRet = 0;

	for (int i=0;i<100;i++)
	{
		//nRet = recv(sock[nport].m_slaSocket,(char *)RxdBuffer, sock[nport].wReadLeg, 0);
		int nRet_ = 0;

		nRet_ = recv(sock[nport].m_slaSocket,((char *)RxdBuffer)+nRet, sock[nport].wReadLeg-nRet, 0);
		if (nRet_>0)
		{
			nRet += nRet_;
		} 
		else
		{
			//CString str;
			//str.Format(_T("revc error = %d"), GetLastError());
			//AppLogOut(str);
			Sleep(1);
			continue;
		}

		//数据为接收数据长度进行数据校验
		if (nRet == sock[nport].wReadLeg)
		{
			break;
		}
		else if (nRet>0 && nRet< sock[nport].wReadLeg)//长度不够需要等待接收
		{
			int nCnt = 0;
			while (nRet<sock[nport].wReadLeg)
			{
				if (nCnt>2)
				{					
					AppLogOut(_T("\n nRet<sock[nport].wReadLeg Err"));
					break;
				}
				nRet += recv(sock[nport].m_slaSocket,(char *)RxdBuffer+nRet, sock[nport].wReadLeg-nRet, 0);
				Sleep(5);
				nCnt++;
			}
			break;
		}
	}
	
	if (INVALID_SOCKET==nRet || SOCKET_ERROR == nRet)
	{
		//g_bConnect = FALSE;
		int nErr = WSAGetLastError();

		WriteErrorInfo(ERROR_RECV,(BYTE*)pBuffer,sock[nport].wWriteLeg,NULL,0,nErr);

		if (WSAETIMEDOUT != nErr)
		{
			g_nCnt--;
		}

		mbtcpClose(nport);
		LeaveCriticalSection(&g_Section);
		
		CString strErr;
		strErr.Format(_T("recv back code:%d"),nRet);
		AppLogOut(strErr);
		return FALSE;			
	}	

	g_nCnt--;
	*RxdLength = nRet;
	if (0>=nRet)
	{
		LeaveCriticalSection(&g_Section);
		
		AppLogOut(_T("\n write Fail:1"));
		return FALSE;
	}

	LeaveCriticalSection(&g_Section);

	//{{新增写数据正确性判断
	
	if (nRet == sock[nport].wReadLeg)
	{
		//return TRUE;
		char* pRdBuff = (char*)RxdBuffer;
		TRACE("\n nRet:%d sock[nport].wReadLeg:%d\n", nRet, sock[nport].wReadLeg);
		//TRACE("pBuffer[0]:%d pBuffer[1]:%d\n", pBuffer[0], pBuffer[1]);
		TRACE("RxdBuffer[0]:%d RxdBuffer[1]:%d\n", pRdBuff[0], pRdBuff[1]);
		if(pBuffer[0]== pRdBuff[0] &&pBuffer[1]== pRdBuff[1])
		{
			return TRUE;
		}
	}
	//}}2017.0323
	
	AppLogOut(_T("\n write Fail:2"));
	return FALSE;
}


SOCKET ModbusTcpExConnect(int nport, int IpPort, DWORD IpAddress)
{
	if (!InitSocket(nport,IpPort,IpAddress))
	{
		return INVALID_SOCKET;
	}

	for (int i=0;i<5;i++)
	{
		if (Connect(nport, IpPort, IpAddress))
		{
			return sock[nport].m_slaSocket;
		} 
		else
		{	
			TRACE("链接失败");
			WriteErrorInfo(ERROR_CONNET,NULL,0);
			if (i>=4)
			{
				return INVALID_SOCKET;
			}
		}
	}

	return INVALID_SOCKET;
}

void ModbusTcpExClose(int nport)
{
	mbtcpClose(nport);
}


/******************************************************************************
1.功能描述    : 设置轴数
2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wNum--运动控制轴的数量
3.返 回 值    : 无
4.注意事项    : 
******************************************************************************/
BOOL _SetAxisNum(WORD wNum, int wLinkId)
{
	BOOL bRet = CModbusTcpApiEx::_Instance(wLinkId)->SetAxisNum(wNum);
	//把轴数写入MW1000地址
	WORD wAddr = AXIS_NUM_ADDR;
	if (bRet)
	{
		SetWord(wLinkId, wAddr,  wNum);
	}
	return bRet;
}


/******************************************************************************
1.功能描述    : 设置位元件状态
2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wAddr--寄存器地址（modbus编址）
bState--位元件状态
3.返 回 值    : TRUE--成功 FALSE--失败  
4.注意事项    : 
******************************************************************************/
BOOL SetCoilState(int wLinkId,WORD wAddr, BOOL bState)
{
	return CModbusTcpApiEx::_Instance(wLinkId)->_SetCoilState(wAddr,bState);
}


/******************************************************************************
1.功能描述    : 设置字（16位）元件状态
2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wAddr--寄存器地址（modbus编址）
wWordValue--16位字元件值
3.返 回 值    : TRUE--成功 FALSE--失败  
4.注意事项    : 
******************************************************************************/
BOOL SetWord(int wLinkId,WORD wAddr, WORD wWordValue)
{
	return CModbusTcpApiEx::_Instance(wLinkId)->_SetWord(wAddr,wWordValue);
}


/******************************************************************************
1.功能描述    : 设置双字（32位）元件状态
2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wAddr--寄存器地址（modbus编址）
wWordValue--16位字元件值
3.返 回 值    : TRUE--成功 FALSE--失败  
4.注意事项    : 低16位在前，高16位在后
******************************************************************************/
BOOL SetDoubleWord(int wLinkId,WORD wAddr, DWORD dwWordValue)
{
	return CModbusTcpApiEx::_Instance(wLinkId)->_SetDoubleWord(wAddr,dwWordValue);
}

