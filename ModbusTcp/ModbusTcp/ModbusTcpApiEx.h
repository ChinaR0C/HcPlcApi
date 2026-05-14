#pragma once 

#include <memory>
#include <stdio.h>
#include <list>
#include <map>
#include "ModbusTcpAPI.h"

using namespace std;
using std::map;
using std::pair;


SOCKET ModbusTcpExConnect(int nport, int IpPort, DWORD IpAddress);
void ModbusTcpExClose(int nport);


struct stWriteData
{
	WORD wAddr;
	WORD wValue;
};
struct ModubsMultWriteData;
class CModbusTcpApiEx
{
public:
	CModbusTcpApiEx(int wLinkId);
	~CModbusTcpApiEx(void);
	//开始处理命令
	void StartProcess();
	void ExConnect();
	//停止处理命令
	void StopProcess();
	AddrTypeInfo* GetLocalBuf();
	AddrTypeInfo* GetLocalBuf_Y();
	void SetLocalBufTable(AddrTypeInfo* pLocalBuf);
	void SetNetIP(int IpPort, DWORD IpAddress){m_nIpPort = IpPort;m_nIpAddress = IpAddress;};
	void SetPlcDeviceType(emPlcDeviceType emType){m_emType = emType;};
	//获取一个命令管理器单件实例的指针
	static CModbusTcpApiEx* _Instance(int wLinkId);
	static void _Releae(int wLinkId);
	static void _ReleaeAll();
	////删除程序中存在的命令管理器实例
	//static void _ReleaseInstance();	
	void AddStarAxisCmd(ModubsMultWriteData* pModubsMultWriteData);
	
 /******************************************************************************
 1.功能描述    : 设置轴数
 2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wNum--运动控制轴的数量
 3.返 回 值    : 无
 4.注意事项    : 
******************************************************************************/
	BOOL SetAxisNum(WORD wNum);
	WORD GetAxisNum();

 
 /******************************************************************************
 1.功能描述    : 设置位元件状态
 2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wAddr--寄存器地址（modbus编址）
                 bState-位元件状态
 3.返 回 值    : TRUE--成功 FALSE--失败  
 4.注意事项    : 
******************************************************************************/
 BOOL _SetCoilState(WORD wAddr, BOOL bState);

 
 /******************************************************************************
 1.功能描述    : 设置字（16位）元件状态
 2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wAddr--寄存器地址（modbus编址）
                 wWordValue--16位字元件值
 3.返 回 值    : TRUE--成功 FALSE--失败  
 4.注意事项    : 
******************************************************************************/
  BOOL _SetWord(WORD wAddr, WORD wWordValue);

  
 /******************************************************************************
 1.功能描述    : 设置双字（32位）元件状态
 2.参    数    : wLinkId--连接号（每连接对应一台PLC）  wAddr--寄存器地址（modbus编址）
                 wWordValue--16位字元件值
 3.返 回 值    : TRUE--成功 FALSE--失败  
 4.注意事项    : 低16位在前，高16位在后
******************************************************************************/
 BOOL _SetDoubleWord(WORD wAddr, DWORD dwWordValue);
 void SetEnableLink(BOOL bEnableLink);
 BOOL GetEnableLink();


protected:
	BOOL GetStarAxisCmd(list<ModubsMultWriteData*> &List);
	int GetWriteCmd(BYTE* pBuf, WORD wBufLen);
	ModubsMultWriteData* GetStarAxisCmd();
	static std::map<WORD,CModbusTcpApiEx*> m_mapInstance;
	//轴数据
	list<ModubsMultWriteData*> m_StarAxisCmdList;

	list<stWriteData> m_WritCoilCmdList;
	list<stWriteData> m_WritRegsCmdList;

	//页面切换队列的临界区
	CRITICAL_SECTION m_csStarAxisCmdList;
	CRITICAL_SECTION m_csWritCoilCmdList;
	CRITICAL_SECTION m_csWritRegsCmdList;


	//线程实际处理函数
	UINT Proc(void);	

	int IncodeConfigCmd(BYTE* pOutPutBuf, AddrTypeInfo* pInfo,WORD& wAckLen);
	WORD GetRegCount(AddrTypeInfo* pInfo);

	BOOL SendConfigBack();

	BOOL ReadDataBlock();

	BOOL UpdataLocalBuf(AddrTypeInfo* pLocalBuf,char* data);
	BOOL SendAxisCmd(ModubsMultWriteData* pAxisCmd);
	BOOL SendMultWriteCmd(BYTE* pBuf, int nLen);
	BOOL UpdataLocalBuf_Y(AddrTypeInfo* pLocalBuf,char* data);
	BOOL SendAxisCmdList(list<ModubsMultWriteData*> &AxisCmdList);

	BOOL DataExchange(const char* pBuffer,int nSendLen, char* RxdBuffer,int* RxdLength);

	//线程函数接口
	static  UINT WINAPI Thread(LPVOID pApiEx)			
	{
		return ((CModbusTcpApiEx*)pApiEx)->Proc();
	}



	static BOOL m_bEnableLink;//
protected:
	//线程退出事件
	HANDLE m_hExitEvent;
	volatile bool m_bExit;
	//线程句柄
	HANDLE m_hThread;
	AddrTypeInfo* m_pLocalBuf;
	AddrTypeInfo* m_pLocalBuf_Y;
	WORD m_wReadDataId;
	BYTE m_SendBuf[4096];
	BYTE m_RecevBuf[4096];
	BYTE m_ReadBlockBuf[10];
	WORD m_wReadBlockAckLen;
	int m_nIpPort;
	WORD m_wLinkId;//链接号
	DWORD m_nIpAddress;
	SOCKET m_slaSocket;

	//轴数
	WORD m_wAxisNum;
	BOOL m_bIsAxisNumChange;

	emPlcDeviceType m_emType;

	BOOL m_bIsConfig;
	int m_nLinkState;
};
