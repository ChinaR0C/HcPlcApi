// ModbusTcp.h : ModbusTcp DLL 的主头文件
//

#pragma once

#ifndef __AFXWIN_H__
	#error "在包含此文件之前包含“stdafx.h”以生成 PCH 文件"
#endif

#include "resource.h"		// 主符号


// CModbusTcpApp
// 有关此类实现的信息，请参阅 ModbusTcp.cpp
//

class CModbusTcpApp : public CWinApp
{
public:
	CModbusTcpApp();
	~CModbusTcpApp();

// 重写
public:
	virtual BOOL InitInstance();
	virtual int ExitInstance( );


	DECLARE_MESSAGE_MAP()
};

int  stopTcp();
int  startTcp();
