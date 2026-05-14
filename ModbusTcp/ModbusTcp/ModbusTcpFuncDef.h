#pragma once 

#include "WinDef.h"
#include "stdio.h"
#include "DefineExport.h"
#include "ModbusTcpGlobals.h"




#define MAX_LINK  512
#define READ_THRED_LINK  256
#define TCP_DEFUL_TIME_OUT  200
extern DWORD g_uiFrameSn;
extern socket_data sock[MAX_LINK];
//CRITICAL_SECTION g_SectionArray[MAX_LINK];
extern CTime g_CurrentTime;
extern int g_nTBase;
extern int g_nCnt;



MODBUS_TCP_DLL_FUNC_EXPORT int checksock(int nport);
MODBUS_TCP_DLL_FUNC_EXPORT  bool WriteData(int nport,BYTE *pData,DWORD dwDataLen,DWORD *pdwWritenLen);
MODBUS_TCP_DLL_FUNC_EXPORT int RecvSockData(int nport, BYTE* buf, const int nRdSize);
MODBUS_TCP_DLL_FUNC_EXPORT bool ReadData(int nport,BYTE *pRdBuf, DWORD dwRdSize, DWORD *pdwBytesRead);
MODBUS_TCP_DLL_FUNC_EXPORT int WriteFilterOfRead(int nport,int node,BYTE uOperType,BYTE *pBuffer,int address,int Count);
MODBUS_TCP_DLL_FUNC_EXPORT int WriteFilterOfWrite(int nport,int node,BYTE uOperType,BYTE *pBuffer,int value,int address);
MODBUS_TCP_DLL_FUNC_EXPORT int WriteFilterOfMutlWrite(int nport,int node,BYTE uOperType,BYTE *pBuffer,WORD *TxdBuffer,int address,int Count);
MODBUS_TCP_DLL_FUNC_EXPORT void AppLogOut(CString strNote);
MODBUS_TCP_DLL_FUNC_EXPORT BOOL FileWriteline(CString& filename,CString& msg);
MODBUS_TCP_DLL_FUNC_EXPORT BOOL CheckData(BYTE* pSendData,BYTE* pRecData);
MODBUS_TCP_DLL_FUNC_EXPORT void WriteMultiData(CString strNote,BYTE* pDataBuffer,int nDataLen);
MODBUS_TCP_DLL_FUNC_EXPORT void WriteErrorInfo(ERRORTYPE errorType,BYTE *pSendBuffer,int nSendLen,BYTE*pRcvBuffer = NULL,int nRcvLen =0,int nErrorCode = 0);
//MODBUS_TCP_DLL_FUNC_EXPORT BOOL Connect(int nport, int IpPort, DWORD IpAddress);