#include "stdafx.h"
#include <Winsock2.h>
#include "ModbusTcpAPI.h"
#include "ModbusTcpFuncDef.h"
#include "ModbusTcpApiEx.h"
#include "ModbusTcpAPI.h"
#include "Include.h"

#define READ_DATA_ID  100
#define CONNET_ID   255
std::map<WORD,CModbusTcpApiEx*> CModbusTcpApiEx::m_mapInstance;

DWORD  g_Ticke = 0;

BOOL CModbusTcpApiEx::m_bEnableLink = FALSE;
CModbusTcpApiEx::CModbusTcpApiEx(int wLinkId)
:m_hThread(NULL)
,m_hExitEvent(NULL)
,m_pLocalBuf(NULL)
,m_pLocalBuf_Y(NULL)
,m_bExit(FALSE)
,m_wReadDataId(0xffff)
,m_slaSocket(INVALID_SOCKET)
,m_wAxisNum(MAX_AXIS_AM600)
,m_bIsAxisNumChange(FALSE)
,m_emType(PLC_DEVICE_AM600)
,m_bIsConfig(FALSE)
,m_nLinkState(0)
{
	m_hExitEvent =  ::CreateEvent(NULL, TRUE, FALSE, NULL);

	InitializeCriticalSection(&m_csStarAxisCmdList);
	InitializeCriticalSection(&m_csWritCoilCmdList);
	InitializeCriticalSection(&m_csWritRegsCmdList);
	ZeroMemory(m_SendBuf,4096);
	ZeroMemory(m_RecevBuf,4096);
	ZeroMemory(m_ReadBlockBuf,10);
	m_wLinkId = wLinkId;
}

//**************************************************************************
// 函数名:   _Instance
// 功能描述:  获取一个命令管理器单件实例的指针
// 访问属性: public 
// 返回值:   CCmdManager*
//**************************************************************************
CModbusTcpApiEx* CModbusTcpApiEx::_Instance(int wLinkId)
{
	map<WORD, CModbusTcpApiEx*>::iterator itfind = m_mapInstance.find(wLinkId);
	if(itfind != m_mapInstance.end())
	{
		return	itfind->second;
	}
	else
	{
		CModbusTcpApiEx* pModbusTcpApiEx = new CModbusTcpApiEx(wLinkId+255);
		m_mapInstance.insert(make_pair(wLinkId, pModbusTcpApiEx));
		return pModbusTcpApiEx;
	}

	return NULL;
}

void CModbusTcpApiEx::_Releae(int wLinkId)
{
	map<WORD, CModbusTcpApiEx*>::iterator itfind = m_mapInstance.find(wLinkId);
	if(itfind != m_mapInstance.end())
	{
		delete	itfind->second;
		m_mapInstance.erase(itfind);
	}
}

void CModbusTcpApiEx::_ReleaeAll()
{
	map<WORD, CModbusTcpApiEx*>::iterator itbegin = m_mapInstance.begin();
	map<WORD, CModbusTcpApiEx*>::iterator itend = m_mapInstance.end();
	for(; itbegin != itend; ++itbegin)
	{
		delete itbegin->second;
	}
	m_mapInstance.clear();
}

CModbusTcpApiEx::~CModbusTcpApiEx(void)
{
	StopProcess();

	if (NULL!=m_pLocalBuf)
	{
		AddrTypeInfo* p = m_pLocalBuf;
		while(p->dwAddrLen != 0)
		{
			free((void *)p->dwAddrStart);
			p++;
		}
		free(m_pLocalBuf);
		m_pLocalBuf = NULL;
	}

	if (NULL!=m_pLocalBuf_Y)
	{
		AddrTypeInfo* p = m_pLocalBuf_Y;
		while(p->dwAddrLen != 0)
		{
			free((void *)p->dwAddrStart);
			p++;
		}
		free(m_pLocalBuf_Y);
		m_pLocalBuf_Y = NULL;
	}

	if(m_hExitEvent != NULL)
	{
		CloseHandle(m_hExitEvent);
		m_hExitEvent = NULL;
	}
}


ModubsMultWriteData* CModbusTcpApiEx::GetStarAxisCmd()
{
	ModubsMultWriteData* pRet = NULL;
	EnterCriticalSection(&m_csStarAxisCmdList);
	list<ModubsMultWriteData*>::iterator itBegin = m_StarAxisCmdList.begin();
	list<ModubsMultWriteData*>::iterator itEnd = m_StarAxisCmdList.end();
	if (itBegin!=itEnd)
	{
		pRet = *itBegin;
		m_StarAxisCmdList.pop_front();
	}
	::LeaveCriticalSection(&m_csStarAxisCmdList);
	return pRet;
}



BOOL CModbusTcpApiEx::GetStarAxisCmd(list<ModubsMultWriteData*> &List)
{
	EnterCriticalSection(&m_csStarAxisCmdList);
	if (m_StarAxisCmdList.size()>0)
	{
		List = m_StarAxisCmdList;
		m_StarAxisCmdList.clear();
	}
	::LeaveCriticalSection(&m_csStarAxisCmdList);
	return TRUE;
}


void CModbusTcpApiEx::AddStarAxisCmd(ModubsMultWriteData* pModubsMultWriteData)
{
	EnterCriticalSection(&m_csStarAxisCmdList);
	m_StarAxisCmdList.push_back(pModubsMultWriteData);
	::LeaveCriticalSection(&m_csStarAxisCmdList);
}

//开始处理命令
void CModbusTcpApiEx::StartProcess()
{
	if(m_hExitEvent != NULL)
		::ResetEvent(m_hExitEvent);

	if( m_hThread == NULL)
	{
		m_bExit = TRUE;
		m_hThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)Thread, (LPVOID)this, 0, NULL);
	}
}

void CModbusTcpApiEx::ExConnect()
{
	m_slaSocket = ModbusTcpExConnect(m_wLinkId,m_nIpPort,m_nIpAddress);
	if (INVALID_SOCKET!=m_slaSocket)
	{
		m_nLinkState = 1;
	}
}

//停止处理命令
void CModbusTcpApiEx::StopProcess()
{
	if(m_hExitEvent != NULL)
		::SetEvent(m_hExitEvent);

	if(m_hThread != NULL)
	{
		m_bExit = FALSE;
		Sleep(1000);
		//获取线程优先级
		int nPriority = ::GetThreadPriority(m_hThread);
		::SetThreadPriority(m_hThread, THREAD_PRIORITY_HIGHEST);

		//唤醒线程
		::ResumeThread(m_hThread);
		DWORD dwRet = WaitForSingleObject(m_hThread, 1000);
		if(dwRet == WAIT_TIMEOUT)
		{
			::TerminateThread(m_hThread, 1);
		}
		::SetThreadPriority(m_hThread, nPriority);
		CloseHandle(m_hThread);
		m_hThread = NULL;
	}
}

WORD CModbusTcpApiEx::GetRegCount(AddrTypeInfo* pInfo)
{

	WORD wNum = 0;
	WORD wRet = 0;
	while(pInfo->dwAddrLen != 0
		&&wNum<m_wAxisNum)
	{
		if(pInfo->dwAddrType == 2 )
		{
			wRet += (WORD)pInfo->dwAddrLen+1;
		}
		else
		{
			wRet += (WORD)pInfo->dwAddrLen*2+1;
		}
		pInfo++;
		wNum++;
	}
	return wRet;
}


BOOL CModbusTcpApiEx::SendAxisCmdList(list<ModubsMultWriteData*> &AxisCmdList)
{
	ZeroMemory(m_SendBuf,4096);
	BYTE* pBuf = m_SendBuf;
	pBuf[0] = (BYTE)(g_uiFrameSn>>8);
	pBuf[1] = (BYTE)g_uiFrameSn;
	g_uiFrameSn++;

	pBuf[2] = 0;
	pBuf[3] = 0;
	WORD wLen = 0;

	BYTE *tmp = pBuf+6;
	//站号固定01
	tmp[wLen++] = 1;
	//功能码0x62
	tmp[wLen++] = 0x62;
	//数据块标识
	tmp[wLen++] = (BYTE)(READ_DATA_ID>>8);
	tmp[wLen++] = (BYTE)READ_DATA_ID;

	//线圈个数Nb
	tmp[wLen++] = 0;
	tmp[wLen++] =AxisCmdList.size();
	//寄存器个数0
	tmp[wLen++] = 0;
	tmp[wLen++] = AxisCmdList.size()*6;

	//轴启动地址
	list<ModubsMultWriteData*>::iterator itBegin; 
	list<ModubsMultWriteData*>::iterator itEnd;
	itEnd = AxisCmdList.end();
	itBegin = AxisCmdList.begin();
	ModubsMultWriteData* pAxisCmd = NULL;
	for(; itBegin != itEnd; ++itBegin)
	{
		pAxisCmd = *itBegin;
		WORD wBitAddr = (WORD)g_dwWiteBitAddr[pAxisCmd->wAxis-1].dwAddrStart;
		tmp[wLen++] = (BYTE)(wBitAddr>>8);
		tmp[wLen++] = (BYTE)wBitAddr;
	}

	itEnd = AxisCmdList.end();
	itBegin = AxisCmdList.begin();
	pAxisCmd = NULL;
	for(; itBegin != itEnd; ++itBegin)
	{
		pAxisCmd = *itBegin;
		WORD wRegAddr = (WORD)g_dwReadAddr[pAxisCmd->wAxis-1].dwAddrStart;	
		wRegAddr+=1;
		////设置轴的目标位置L（32位）
		tmp[wLen++] = (BYTE)(wRegAddr>>8);
		tmp[wLen++] = (BYTE)wRegAddr;	
		//设置轴的目标位置H（32位）
		wRegAddr+=1;
		tmp[wLen++] = (BYTE)(wRegAddr>>8);
		tmp[wLen++] = (BYTE)wRegAddr;	

		//设置轴的目标速度L（32位）
		wRegAddr+=1;
		tmp[wLen++] = (BYTE)(wRegAddr>>8);
		tmp[wLen++] = (BYTE)wRegAddr;	
		//设置轴的目标速度H（32位）
		wRegAddr+=1;
		tmp[wLen++] = (BYTE)(wRegAddr>>8);
		tmp[wLen++] = (BYTE)wRegAddr;	

		//设置运行的加减速时间L（32位）
		wRegAddr+=1;
		tmp[wLen++] = (BYTE)(wRegAddr>>8);
		tmp[wLen++] = (BYTE)wRegAddr;	
		//设置运行的加减速时间H（32位）
		wRegAddr+=1;
		tmp[wLen++] = (BYTE)(wRegAddr>>8);
		tmp[wLen++] = (BYTE)wRegAddr;
	}

	for(int i=0;i<(int)((AxisCmdList.size()+7)/8);i++)
	{
		//启动轴
		tmp[wLen++] = 0xFF;
	}

	itEnd = AxisCmdList.end();
	itBegin = AxisCmdList.begin();
	pAxisCmd = NULL;
	for(; itBegin != itEnd; ++itBegin)
	{
		pAxisCmd = *itBegin;
		//设置轴的目标位置L（32位）	
		tmp[wLen++] = (BYTE)(LOWORD(pAxisCmd->dwPos)>>8);
		tmp[wLen++] = (BYTE)LOWORD(pAxisCmd->dwPos);	
		tmp[wLen++] = (BYTE)(HIWORD(pAxisCmd->dwPos)>>8);
		tmp[wLen++] = (BYTE)HIWORD(pAxisCmd->dwPos);	
		//设置轴的目标速度H（32位）
		tmp[wLen++] = (BYTE)(LOWORD(pAxisCmd->dwVel)>>8);
		tmp[wLen++] = (BYTE)LOWORD(pAxisCmd->dwVel);	
		tmp[wLen++] = (BYTE)(HIWORD(pAxisCmd->dwVel)>>8);
		tmp[wLen++] = (BYTE)HIWORD(pAxisCmd->dwVel);	
		//设置运行的加减速时间H（32位）	
		tmp[wLen++] = (BYTE)(LOWORD(pAxisCmd->dwTacc)>>8);
		tmp[wLen++] = (BYTE)LOWORD(pAxisCmd->dwTacc);
		tmp[wLen++] = (BYTE)(HIWORD(pAxisCmd->dwTacc)>>8);
		tmp[wLen++] = (BYTE)HIWORD(pAxisCmd->dwTacc);
	}

	pBuf[4] = (BYTE)((wLen)>>8);
	pBuf[5] = (BYTE)wLen;

	int nRecveLen = m_wReadBlockAckLen+1;
	BOOL bRet = DataExchange((char*)m_SendBuf, wLen+6,(char*)m_RecevBuf,&nRecveLen);
	if (bRet)
	{
		//更新数据
		UpdataLocalBuf(GetLocalBuf(),(char*)m_RecevBuf+15);
	}

	return bRet;
}


BOOL CModbusTcpApiEx::SendMultWriteCmd(BYTE* pBuf, int nLen)
{
	int nRecveLen = m_wReadBlockAckLen+1;
	BOOL bRet = DataExchange((char*)pBuf, nLen,(char*)m_RecevBuf,&nRecveLen);
	if (bRet)
	{
		//更新数据
		UpdataLocalBuf(GetLocalBuf(),(char*)m_RecevBuf+15);
	}

	return bRet;
}

BOOL CModbusTcpApiEx::SendAxisCmd(ModubsMultWriteData* pAxisCmd)
{
	ZeroMemory(m_SendBuf,4096);
	BYTE* pBuf = m_SendBuf;
	pBuf[0] = (BYTE)(g_uiFrameSn>>8);
	pBuf[1] = (BYTE)g_uiFrameSn;
	g_uiFrameSn++;

	pBuf[2] = 0;
	pBuf[3] = 0;
	WORD wLen = 0;

	BYTE *tmp = pBuf+6;
	//站号固定01
	tmp[wLen++] = 1;
	//功能码0x62
	tmp[wLen++] = 0x62;
	//数据块标识
	tmp[wLen++] = (BYTE)(READ_DATA_ID>>8);
	tmp[wLen++] = (BYTE)READ_DATA_ID;

	//线圈个数Nb
	tmp[wLen++] = 0;
	tmp[wLen++] = 1;
	//寄存器个数0
	tmp[wLen++] = 0;
	tmp[wLen++] = 6;

	//轴启动地址
	WORD wBitAddr = (WORD)g_dwWiteBitAddr[pAxisCmd->wAxis-1].dwAddrStart;
	tmp[wLen++] = (BYTE)(wBitAddr>>8);
	tmp[wLen++] = (BYTE)wBitAddr;
	WORD wRegAddr = (WORD)g_dwReadAddr[pAxisCmd->wAxis-1].dwAddrStart;
	wRegAddr+=1;

	////设置轴的目标位置L（32位）
	tmp[wLen++] = (BYTE)(wRegAddr>>8);
	tmp[wLen++] = (BYTE)wRegAddr;	
	//设置轴的目标位置H（32位）
	wRegAddr+=1;
	tmp[wLen++] = (BYTE)(wRegAddr>>8);
	tmp[wLen++] = (BYTE)wRegAddr;	

	//设置轴的目标速度L（32位）
	wRegAddr+=1;
	tmp[wLen++] = (BYTE)(wRegAddr>>8);
	tmp[wLen++] = (BYTE)wRegAddr;	
	//设置轴的目标速度H（32位）
	wRegAddr+=1;
	tmp[wLen++] = (BYTE)(wRegAddr>>8);
	tmp[wLen++] = (BYTE)wRegAddr;	

	//设置运行的加减速时间L（32位）
	wRegAddr+=1;
	tmp[wLen++] = (BYTE)(wRegAddr>>8);
	tmp[wLen++] = (BYTE)wRegAddr;	
	//设置运行的加减速时间H（32位）
	wRegAddr+=1;
	tmp[wLen++] = (BYTE)(wRegAddr>>8);
	tmp[wLen++] = (BYTE)wRegAddr;	

	//启动轴
	tmp[wLen++] = 1;

	//设置轴的目标位置L（32位）	
	tmp[wLen++] = (BYTE)(LOWORD(pAxisCmd->dwPos)>>8);
	tmp[wLen++] = (BYTE)LOWORD(pAxisCmd->dwPos);	
	tmp[wLen++] = (BYTE)(HIWORD(pAxisCmd->dwPos)>>8);
	tmp[wLen++] = (BYTE)HIWORD(pAxisCmd->dwPos);	
	//设置轴的目标速度H（32位）
	tmp[wLen++] = (BYTE)(LOWORD(pAxisCmd->dwVel)>>8);
	tmp[wLen++] = (BYTE)LOWORD(pAxisCmd->dwVel);	
	tmp[wLen++] = (BYTE)(HIWORD(pAxisCmd->dwVel)>>8);
	tmp[wLen++] = (BYTE)HIWORD(pAxisCmd->dwVel);	
	//设置运行的加减速时间H（32位）	
	tmp[wLen++] = (BYTE)(LOWORD(pAxisCmd->dwTacc)>>8);
	tmp[wLen++] = (BYTE)LOWORD(pAxisCmd->dwTacc);
	tmp[wLen++] = (BYTE)(HIWORD(pAxisCmd->dwTacc)>>8);
	tmp[wLen++] = (BYTE)HIWORD(pAxisCmd->dwTacc);


	pBuf[4] = (BYTE)((wLen)>>8);
	pBuf[5] = (BYTE)wLen;

	int nRecveLen = m_wReadBlockAckLen+1;
	BOOL bRet = DataExchange((char*)m_SendBuf, wLen+6,(char*)m_RecevBuf,&nRecveLen);
	if (bRet)
	{
		//更新数据
		UpdataLocalBuf(GetLocalBuf(),(char*)m_RecevBuf+15);
	}

	return bRet;
}

BOOL CModbusTcpApiEx::SendConfigBack()
{
	WORD wAckLen = 0;
	int nLen = 0;
	switch (m_emType)
	{
	case PLC_DEVICE_AM600:
		{
			nLen = IncodeConfigCmd(m_SendBuf,g_dwReadAddr,wAckLen);
		}
		break;
	case PLC_DEVICE_H3U:
		{
			nLen = IncodeConfigCmd(m_SendBuf,g_dwReadAddr_H3u,wAckLen);
		}
		break;
	}

	if (nLen==0||nLen>4096||wAckLen==0)
	{
		return FALSE;
	}

	int nRecveLen = wAckLen;
	BOOL bRet = DataExchange((char*)m_SendBuf, nLen,(char*)m_RecevBuf,&nRecveLen);
	if (bRet)
	{
		memcpy(m_ReadBlockBuf,m_SendBuf,10);
		m_ReadBlockBuf[4] = 0;
		m_ReadBlockBuf[5] = 4;
		m_ReadBlockBuf[7] = 0x61;
		m_wReadBlockAckLen = wAckLen;

		//更新数据
		UpdataLocalBuf(GetLocalBuf(),(char*)m_RecevBuf+14);
		m_bIsConfig = TRUE;
	}
	return bRet;
}


BOOL CModbusTcpApiEx::ReadDataBlock()
{
	int nRecveLen = m_wReadBlockAckLen;
	BOOL bRet = DataExchange((char*)m_ReadBlockBuf, 10,(char*)m_RecevBuf,&nRecveLen);
	if (0<bRet)
	{
		//更新数据
		UpdataLocalBuf(GetLocalBuf(),(char*)m_RecevBuf+14);
	}
	return bRet;
}


BOOL CModbusTcpApiEx::UpdataLocalBuf_Y(AddrTypeInfo* pLocalBuf,char* data)
{
	if (NULL==pLocalBuf)
	{
		return FALSE;
	}

	char* tmp = data;
	while(pLocalBuf->dwAddrLen != 0)
	{
		DWORD dwLen = (pLocalBuf->dwAddrLen + 1) * pLocalBuf->dwAddrType;
		memcpy((char*)pLocalBuf->dwAddrStart,tmp,dwLen);
		tmp += dwLen;

		pLocalBuf++;
	}

	return TRUE;
}


BOOL CModbusTcpApiEx::UpdataLocalBuf(AddrTypeInfo* pLocalBuf,char* data)
{
	if (NULL==pLocalBuf)
	{
		return FALSE;
	}

	int nTemp = 0;
	char* tmp = data;
	WORD wNum = 0;
	while(pLocalBuf->dwAddrLen != 0
		&&wNum<m_wAxisNum
		)
	{
		DWORD dwLen = (pLocalBuf->dwAddrLen + 1) * pLocalBuf->dwAddrType;
		memcpy((char*)pLocalBuf->dwAddrStart,tmp,dwLen);

		//if (nTemp++<6)
		//{
		//	char* p = (char*)tmp;
		//	p += 10*2;
		//	WORD wValue = 0;
		//	memcpy(&wValue,p,2);
		//	if (0==wValue)
		//	{
		//		CString str;
		//		str.Format(_T("revc State = %d"), wValue);
		//		AppLogOut(str);
		//	}
		//}

		tmp += dwLen;
		pLocalBuf++;
		wNum++;
	}

	UpdataLocalBuf_Y(GetLocalBuf_Y(),tmp);

	return TRUE;
}


int CModbusTcpApiEx::IncodeConfigCmd(BYTE* pOutBuf,AddrTypeInfo* pInfo,WORD& wAckLen)
{
	//ZeroMemory(pOutBuf,4096);
	if (NULL==pOutBuf)
	{
		return 0;
	}

	pOutBuf[0] = (BYTE)(g_uiFrameSn>>8);
	pOutBuf[1] = (BYTE)g_uiFrameSn;
	g_uiFrameSn++;

	pOutBuf[2] = 0;
	pOutBuf[3] = 0;
	WORD wLen = 0;

	BYTE *tmp = pOutBuf+6;
	//站号固定01
	tmp[wLen++] = 1;
	//功能码0x60
	tmp[wLen++] = 0x60;
	//数据块标识
	tmp[wLen++] = (BYTE)(READ_DATA_ID>>8);
	tmp[wLen++] = (BYTE)READ_DATA_ID;

	//线圈个数Nb
	tmp[wLen++] = 0;
	tmp[wLen++] = 0;
	
	//寄存器个数
	WORD wRegs = 0;
	switch (m_emType)
	{
	case PLC_DEVICE_AM600:
		{
			wRegs = GetRegCount(pInfo)+(g_dwReadAddr_Y[0].dwAddrLen+1)*2;
		}
		break;
	case PLC_DEVICE_H3U:
		{
			wRegs = GetRegCount(pInfo)+(g_dwReadAddr_H3u_Y[0].dwAddrLen+1)*2;
		}
		break;
	}
	tmp[wLen++] = (BYTE)(wRegs>>8);
	tmp[wLen++] = (BYTE)wRegs;

	//寄存器地址0～寄存器地址Nd-1
	WORD wNum = 0;
	while(pInfo->dwAddrLen != 0
		&&wNum<m_wAxisNum
		)
	{
		for (WORD i=0;i<=pInfo->dwAddrLen;i++)
		{
			tmp[wLen++] = (BYTE)((pInfo->dwAddrStart+i)>>8);
			tmp[wLen++] = (BYTE)(pInfo->dwAddrStart+i);
		}
		pInfo++;
		wNum++;
	}
	
	//Y变量g_dwReadAddr_Y
	AddrTypeInfo* pInfo_Y = NULL;
	switch (m_emType)
	{
	case PLC_DEVICE_AM600:
		{
			pInfo_Y = g_dwReadAddr_Y;
		}
		break;
	case PLC_DEVICE_H3U:
		{
			pInfo_Y = g_dwReadAddr_H3u_Y;
		}
		break;
	}

	while(pInfo_Y->dwAddrLen != 0)
	{
		for (WORD i=0;i<=pInfo_Y->dwAddrLen;i++)
		{
			tmp[wLen++] = (BYTE)((pInfo_Y->dwAddrStart+i)>>8);
			tmp[wLen++] = (BYTE)(pInfo_Y->dwAddrStart+i);
		}
		pInfo_Y++;
	}

	pOutBuf[4] = (BYTE)((wLen)>>8);
	pOutBuf[5] = (BYTE)wLen;
	wAckLen = 14 + wRegs*2;

	return wLen + 6;
}


/******************************************************************************
 1.函数名称         :DataExchange(int nport,const char* pBuffer,int* RxdBuffer,int* RxdLength)
 2.参    数 		: 
 3.返 回 值       	:	
 4.功能描述  		: 数据交换处理
 5.注意事项         : 
******************************************************************************/
int CModbusTcpApiEx::DataExchange(const char* pBuffer,int nSendLen, char* RxdBuffer,int* RxdLength)
{
	int nRet;
	//发送超时为5ms
	for (int i = 0;i<2;i++)
	{
		nRet = send(m_slaSocket,(const char *)pBuffer, nSendLen, 0);				
		if (nRet == -1)
		{
			Sleep(TCP_DEFUL_TIME_OUT);
			continue;
		}
		else
		{
			break;
		}
	}

	nRet = 0;
	for (int i = 0;i<5;i++)
	{	
		//int nBeginTime__ = GetTickCount();
		int nRet_ = 0;
		nRet_ = recv(m_slaSocket,(char *)RxdBuffer+nRet, *RxdLength-nRet, 0);
		if (nRet_>0)
		{
			nRet += nRet_;
		} 
		else
		{
			CString str;
			str.Format(_T("revc error = %d"), GetLastError());
			AppLogOut(str);
			Sleep(5);
			continue;
		}

		
		//数据为接收数据长度进行数据校验
		if (nRet == *RxdLength)
		{
			//TRACE("\n recv time：%d",GetTickCount()-nBeginTime__);
			break;
		}
		else
		{
			////TRACE("\n recv TimeOut");		
			//CString str;
			//str.Format(_T("%d %d"),nRet,GetLastError());
			//AfxMessageBox(str);	 
		}	

	}

	*RxdLength = nRet;
	if (nRet<=0)
	{
		return FALSE;
	}

	return nRet;
}


UINT CModbusTcpApiEx::Proc(void)
{
	Sleep(1000);

	DWORD dwRet = 0;
	ModubsMultWriteData* pAxisCmd = NULL;
	list<ModubsMultWriteData*> MultWriteCmdList;
	MultWriteCmdList.clear();

	//批量写命令帧长度
	int nMultWriteCmdLen = 0;
	int nSendMultWriteConst  =  0;
	int nRendErrorConst  =  0;

	while(m_bExit)
	{
		if (INVALID_SOCKET==m_slaSocket)
		{
			//m_slaSocket = ModbusTcpExConnect(m_wLinkId,m_nIpPort,m_nIpAddress);
			m_bIsConfig = FALSE;
			ExConnect();
			Sleep(TCP_DEFUL_TIME_OUT);

			AppLogOut(_T("连接从站失败"));
			continue;
		}

		if (!m_bIsConfig)
		{
			//发送注册包
			SendConfigBack();
		}

		//是否改变轴数
		if (m_bIsAxisNumChange)
		{
			if(SendConfigBack())
			{
				m_bIsAxisNumChange = FALSE;
			}
		}
		
		//是否有批量写命令（包含所有的写命令）
		if (0==nMultWriteCmdLen)
		{
			nMultWriteCmdLen = GetWriteCmd(m_SendBuf,4096);
			nSendMultWriteConst =  0;
		}		
		if (nMultWriteCmdLen>0)
		{

			//DWORD dwTiket = GetTickCount();
			nSendMultWriteConst++;
			if(!SendMultWriteCmd(m_SendBuf,nMultWriteCmdLen))
			{
				ModbusTcpExClose(m_wLinkId);
				m_slaSocket = INVALID_SOCKET;

				{
					CString str;
					str.Format(_T("第%d次写失败"), nMultWriteCmdLen);
					AppLogOut(str);
				}
				//发送失败超过6次即丢弃
				if (nSendMultWriteConst>6)
				{
					nSendMultWriteConst = 0;
					nMultWriteCmdLen = 0;

					{
						AppLogOut(_T("写命令丢弃"));
					}

					m_nLinkState = 0;
				}

			}
			else
			{
				CString str;
				str.Format(_T("\n write %d"),GetTickCount() - g_Ticke);
				AppLogOut(str);
				//发送成功后清零
				nSendMultWriteConst = 0;
				nMultWriteCmdLen = 0;
				m_nLinkState = 1;
			}

			//TRACE(_T("\n write %d"),GetTickCount() - g_Ticke);
			continue;
		}

		//发送读取已经注册过的数据块
		if (!ReadDataBlock())
		{
			ModbusTcpExClose(m_wLinkId);
			m_slaSocket = INVALID_SOCKET;
			nRendErrorConst++;
			if (nSendMultWriteConst>6)
			{
				m_nLinkState = 0;
			}
		}
		else
		{
			nRendErrorConst = 0;
			m_nLinkState = 1;
		}

	}

	return 0;
}

AddrTypeInfo* CModbusTcpApiEx::GetLocalBuf_Y()
{
	if(!GetEnableLink())
	{
		return 0;
	}


	if(NULL != m_pLocalBuf_Y)
	{
		return m_pLocalBuf_Y;
	}
	else
	{


		switch (m_emType)
		{
		case PLC_DEVICE_AM600:
			{
				m_pLocalBuf_Y = (AddrTypeInfo *)malloc(sizeof(g_dwReadAddr_Y));
				memcpy(m_pLocalBuf_Y, g_dwReadAddr_Y, sizeof(g_dwReadAddr_Y));
				SetLocalBufTable(m_pLocalBuf_Y);
			}
			break;
		case PLC_DEVICE_H3U:
			{
				m_pLocalBuf_Y = (AddrTypeInfo *)malloc(sizeof(g_dwReadAddr_H3u_Y));
				memcpy(m_pLocalBuf_Y, g_dwReadAddr_H3u_Y, sizeof(g_dwReadAddr_H3u_Y));
				SetLocalBufTable(m_pLocalBuf_Y);
			}
			break;
		}

		return m_pLocalBuf_Y;
	}
}

AddrTypeInfo* CModbusTcpApiEx::GetLocalBuf()
{
	if(!GetEnableLink())
	{
		return 0;
	}


	if(NULL != m_pLocalBuf)
	{
		return m_pLocalBuf;
	}
	else
	{
		switch (m_emType)
		{
		case PLC_DEVICE_AM600:
			{
				m_pLocalBuf = (AddrTypeInfo *)malloc(sizeof(g_dwReadAddr));
				memcpy(m_pLocalBuf, g_dwReadAddr, sizeof(g_dwReadAddr));
				SetLocalBufTable(m_pLocalBuf);
			}
			break;
		case PLC_DEVICE_H3U:
			{
				m_pLocalBuf = (AddrTypeInfo *)malloc(sizeof(g_dwReadAddr_H3u));
				memcpy(m_pLocalBuf, g_dwReadAddr_H3u, sizeof(g_dwReadAddr_H3u));
				SetLocalBufTable(m_pLocalBuf);
			}
			break;
		}

		return m_pLocalBuf;
	}
}


void CModbusTcpApiEx::SetLocalBufTable(AddrTypeInfo* pLocalBuf)
{
	while(pLocalBuf->dwAddrLen != 0)
	{
		if(pLocalBuf->dwAddrType == 0 )
			pLocalBuf->dwAddrStart = (DWORD)(calloc((pLocalBuf->dwAddrLen  + 16) / 8, 1));
		else
			pLocalBuf->dwAddrStart = (DWORD)(calloc((pLocalBuf->dwAddrLen + 1) * pLocalBuf->dwAddrType, 1));

		pLocalBuf++;
	}
}



 /******************************************************************************
 1.功能描述    : 设置轴数
 2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wNum--运动控制轴的数量
 3.返 回 值    : 无
 4.注意事项    : 
******************************************************************************/
 BOOL CModbusTcpApiEx::SetAxisNum(WORD wNum)
 {
	 if (m_emType==PLC_DEVICE_H3U)
	 {
		 if (wNum>MAX_AXIS_H3U)
		 {
			 return  FALSE;
		 } 
	 } 
	 else if (m_emType==PLC_DEVICE_AM600)
	 {
		 if (wNum>MAX_AXIS_AM600)
		 {
			 return  FALSE;
		 } 
	 }
	 m_wAxisNum = wNum;
	 m_bIsAxisNumChange = TRUE;

	 return TRUE;
 }


 WORD CModbusTcpApiEx::GetAxisNum()
 {		
	 return m_wAxisNum;
 }


 /******************************************************************************
 1.功能描述    : 设置位元件状态
 2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wAddr--寄存器地址（modbus编址）
                 bState--位元件状态
 3.返 回 值    : TRUE--成功 FALSE--失败  
 4.注意事项    : 
******************************************************************************/
 BOOL CModbusTcpApiEx::_SetCoilState(WORD wAddr, BOOL bState)
 {

	g_Ticke =  GetTickCount();

	 if (!m_bEnableLink)
	 {
		 TRACE(_T("!m_bEnableLink"));
		 return FALSE;
	 }


	 //TRACE(_T("\n list in"));
	 if (!m_nLinkState)
	 {
		 TRACE(_T("!m_bEnableLink"));
		 return FALSE;
	 }

	 //if (INVALID_SOCKET==m_slaSocket)
	 //{
		// TRACE(_T("INVALID_SOCKET==m_slaSocket"));
		// 
		// return FALSE;
	 //}

	 stWriteData data;
	 data.wAddr = wAddr;
	 data.wValue = bState;

	 EnterCriticalSection(&m_csWritCoilCmdList);
	 m_WritCoilCmdList.push_back(data);
	 ::LeaveCriticalSection(&m_csWritCoilCmdList);

	 return TRUE;
 }

 
 /******************************************************************************
 1.功能描述    : 设置字（16位）元件状态
 2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wAddr--寄存器地址（modbus编址）
                 wWordValue--16位字元件值
 3.返 回 值    : TRUE--成功 FALSE--失败  
 4.注意事项    : 
******************************************************************************/
  BOOL CModbusTcpApiEx::_SetWord(WORD wAddr, WORD wWordValue)
  {
	  if (!m_bEnableLink)
	  {
		  return FALSE;
	  }

	  //if (INVALID_SOCKET==m_slaSocket)
	  //{
		 // return FALSE;
	  //}
	  if (!m_nLinkState)
	  {
		  TRACE(_T("!m_bEnableLink"));
		  return FALSE;
	  }


	 stWriteData data;
	 data.wAddr = wAddr;
	 data.wValue = wWordValue;
	 EnterCriticalSection(&m_csWritRegsCmdList);
	 m_WritRegsCmdList.push_back(data);
	 ::LeaveCriticalSection(&m_csWritRegsCmdList);
	 return TRUE;
 }


 /******************************************************************************
 1.功能描述    : 设置双字（32位）元件状态
 2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wAddr--寄存器地址（modbus编址）
                 wWordValue--16位字元件值
 3.返 回 值    : TRUE--成功 FALSE--失败  
 4.注意事项    : 低16位在前，高16位在后
******************************************************************************/
 BOOL CModbusTcpApiEx::_SetDoubleWord(WORD wAddr, DWORD dwWordValue)
 {
	 if (!m_bEnableLink)
	 {
		 return FALSE;
	 }
	 //if (INVALID_SOCKET==m_slaSocket)
	 //{
		// return FALSE;
	 //}
	 if (!m_nLinkState)
	 {
		 TRACE(_T("!m_bEnableLink"));
		 return FALSE;
	 }


	 stWriteData data_L;
	 data_L.wAddr = wAddr;
	 data_L.wValue = LOWORD(dwWordValue);	
	 stWriteData data_H;
	 data_H.wAddr = wAddr+1;
	 data_H.wValue = HIWORD(dwWordValue);	

	 EnterCriticalSection(&m_csWritRegsCmdList);
	 m_WritRegsCmdList.push_back(data_L);
	 m_WritRegsCmdList.push_back(data_H);
	 ::LeaveCriticalSection(&m_csWritRegsCmdList);
	 return TRUE;
 }


 int CModbusTcpApiEx::GetWriteCmd(BYTE* pBuf, WORD wBufLen)
 {
	 list<stWriteData> CoilCmdList;
	 list<stWriteData> RegsCmdList;
	 EnterCriticalSection(&m_csWritRegsCmdList);
	 if (m_WritRegsCmdList.size()<=180)
	 {
		 RegsCmdList = m_WritRegsCmdList;
		 m_WritRegsCmdList.clear();
	 } 
	 else
	 {
		 for (int i=0;i<180;i++)
		 {
			 RegsCmdList.push_back(m_WritRegsCmdList.front());
			 m_WritRegsCmdList.pop_front();
		 }
	 }
	 ::LeaveCriticalSection(&m_csWritRegsCmdList);

	 EnterCriticalSection(&m_csWritCoilCmdList);
	 if (m_WritCoilCmdList.size()<=30)
	 {
		 CoilCmdList = m_WritCoilCmdList;
		 m_WritCoilCmdList.clear();
	 } 
	 else
	 {
		 for (int i=0;i<30;i++)
		 {
			 CoilCmdList.push_back(m_WritCoilCmdList.front());
			 m_WritCoilCmdList.pop_front();
		 }
	 }
	 ::LeaveCriticalSection(&m_csWritCoilCmdList);

	 if (CoilCmdList.empty()&&RegsCmdList.empty())
	 {
		 return 0;
	 }


	 ZeroMemory(pBuf,wBufLen);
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
	 //数据块标识
	 tmp[wLen++] = (BYTE)(READ_DATA_ID>>8);
	 tmp[wLen++] = (BYTE)READ_DATA_ID;

	 //线圈个数Nb
	 WORD wCoils = CoilCmdList.size();
	 tmp[wLen++] = (BYTE) (wCoils>>8);
	 tmp[wLen++] = (BYTE) (wCoils);
	 //寄存器个数0
	 WORD wRegss = RegsCmdList.size();
	 tmp[wLen++] = (BYTE) (wRegss>>8);
	 tmp[wLen++] = (BYTE) (wRegss);

	 //位元件地址
	 list<stWriteData>::iterator itBeginCoilList; 
	 list<stWriteData>::iterator itEndCoilList;
	 itEndCoilList = CoilCmdList.end();
	 itBeginCoilList = CoilCmdList.begin();	 
	 for(; itBeginCoilList != itEndCoilList; ++itBeginCoilList)
	 {
		 stWriteData  Data = *itBeginCoilList;
		 tmp[wLen++] = (BYTE)( Data.wAddr>>8);
		 tmp[wLen++] = (BYTE)Data.wAddr;
		 if (wBufLen<wLen+6)
		 {
			 return 0;
		 }
	 }

	 //字元件地址
	 list<stWriteData>::iterator itBeginRegsList; 
	 list<stWriteData>::iterator itEndRegsList;
	 itEndRegsList = RegsCmdList.end();
	 itBeginRegsList = RegsCmdList.begin();	 
	 for(; itBeginRegsList != itEndRegsList; ++itBeginRegsList)
	 {
		 stWriteData  Data = *itBeginRegsList;
		 tmp[wLen++] = (BYTE)( Data.wAddr>>8);
		 tmp[wLen++] = (BYTE)Data.wAddr;
		 if (wBufLen<wLen+6)
		 {
			 return 0;
		 }
	 }

	 //元件状态
	 itEndCoilList = CoilCmdList.end();
	 itBeginCoilList = CoilCmdList.begin();
	 BYTE byBits = 0;
	 for(; itBeginCoilList != itEndCoilList; ++itBeginCoilList)
	 {
		 if (byBits>=8)
		 {
			 wLen++;
			 byBits = 0;

			 if (wBufLen<wLen+6)
			 {
				 return 0;
			 }
		 }
		 stWriteData  Data = *itBeginCoilList;
		 BYTE BitData = Data.wValue>0?1:0;
		 tmp[wLen] |= (BYTE)( BitData<<byBits);
		 byBits++;
	 }
     if (wCoils>0)
	 {
		 wLen++;
	 }

	 //字元件值
	 itEndRegsList = RegsCmdList.end();
	 itBeginRegsList = RegsCmdList.begin();	 
	 for(; itBeginRegsList != itEndRegsList; ++itBeginRegsList)
	 {
		 stWriteData  Data = *itBeginRegsList;
		 tmp[wLen++] = (BYTE)( Data.wValue>>8);
		 tmp[wLen++] = (BYTE)Data.wValue;
		 if (wBufLen<wLen+6)
		 {
			 return 0;
		 }
	 }

	 pBuf[4] = (BYTE)((wLen)>>8);
	 pBuf[5] = (BYTE)wLen;


	 return wLen + 6;
 }

 void CModbusTcpApiEx::SetEnableLink(BOOL bEnableLink)
 {
	 m_bEnableLink = bEnableLink;
 }

 BOOL CModbusTcpApiEx::GetEnableLink()
 {
	 return m_bEnableLink;
 }