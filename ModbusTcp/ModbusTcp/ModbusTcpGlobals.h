#pragma once
#include "DefineExport.h"

#define  SIO_KEEPALIVE_VALS          _WSAIOW(IOC_VENDOR,4)  

typedef  struct  MODBUS_TCP_DLL_FUNC_EXPORT SOCKET_DATA 
{
	int m_slaSocket;
	int IpPort;
	DWORD IpAddress;
	DWORD DelayTime;
	DWORD TimeOut;
	WORD wWriteLeg;
	WORD wReadLeg;
	char* User;
	
}socket_data;

struct MODBUS_TCP_DLL_FUNC_EXPORT tcp_keepalive 
{
	u_long  onoff;
	u_long  keepalivetime;
	u_long  keepaliveinterval;
};

typedef  enum  MODBUS_TCP_DLL_FUNC_EXPORT emModbusCmd
{
	ModbusCmd_Read_Coil_01          = 0x01, 
	ModbusCmd_Read_Coil_02          = 0x02, 
	ModbusCmd_Read_Regs_03          = 0x03, 
	ModbusCmd_Read_Regs_04          = 0x04,  
	ModbusCmd_Write_Coil            = 0x05,
	ModbusCmd_Write_Regs            = 0x06,
	ModbusCmd_Write_MutlCoils       = 0x0F,
	ModbusCmd_Write_MutlRegs        = 0x10,

	ModbusHMICmd_Read_Coil_01          = 0x31, 
	ModbusHMICmd_Read_Coil_02          = 0x32, 
	ModbusHMICmd_Read_Regs_03          = 0x33, 
	ModbusHMICmd_Read_Regs_04          = 0x34,  
	ModbusHMICmd_Write_Coil            = 0x35,
	ModbusHMICmd_Write_Regs            = 0x36,
	ModbusHMICmd_Write_MutlCoils       = 0x3F,
	ModbusHMICmd_Write_MutlRegs        = 0x40

}MODBUSERRCODE;

typedef  enum  MODBUS_TCP_DLL_FUNC_EXPORT emErrorType
{
	ERROR_SEND                         = 0,
	ERROR_RECV                         = 1,
	ERROR_CHECK                        = 2,
	ERROR_CONNET                       = 3
	
}ERRORTYPE;