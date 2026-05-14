
// SandarModbusDemoDlg.h : 头文件
//

#pragma once
#include "afxcmn.h"
#include "afxwin.h"

#include "Include.h"

static CString g_DeviceType[]=
{
_T("H3u")
,_T("Am600")
,_T("H5u")
,_T("")
};

static CString g_DataType[]=
{_T("十六进制")
,_T("十进制")
,_T("浮点数")
,_T("")
};



static CString g_H3uRegs[] = 
{_T("Y")
,_T("X")			
,_T("S")
,_T("M")	
,_T("TB")	
,_T("TW")
,_T("CB")
,_T("CW")
,_T("DW")
,_T("CW2")
,_T("SM")
,_T("SD")
,_T("R")
,_T("")
};

static CString g_H5uRegs[] = 
{_T("Y")
,_T("X")			
,_T("S")
,_T("M")
,_T("B")
,_T("D")
,_T("R")
,_T("")
};

static CString g_Am600Regs[] = 
{_T("QX")
,_T("MW")			
,_T("")
};


// CSandarModbusDemoDlg 对话框
class CSandarModbusDemoDlg : public CDialog
{
// 构造
public:
	CSandarModbusDemoDlg(CWnd* pParent = NULL);	// 标准构造函数

// 对话框数据
	enum { IDD = IDD_SANDARMODBUSDEMO_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持


// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnCbnSelendcancelComboDeviceType();
	afx_msg void OnBnClickedButtonConnetion();
	afx_msg void OnBnClickedButtonAddRow();
	afx_msg void OnBnClickedButtonDeleteRow();
	afx_msg void OnBnClickedButtonReadData();
	afx_msg void OnBnClickedButtonWrite();
	afx_msg void OnCbnSelchangeComboDeviceType();
	afx_msg void OnCbnSelchangeComboDataType();
	afx_msg void OnCbnSelchangeComboDataType2();
	afx_msg void OnCbnSelchangeComboDataType3();
	afx_msg void OnCbnSelchangeComboDataType4();
	afx_msg void OnCbnSelchangeComboDataType5();
	afx_msg void OnCbnSelchangeComboDataType6();
	afx_msg void OnCbnSelchangeComboDataType7();
	afx_msg void OnCbnSelchangeComboDataType8();
	afx_msg void OnCbnSelchangeComboDataType9();
	afx_msg void OnCbnSelchangeComboDataType10();
	afx_msg void OnTimer(UINT_PTR nIDEvent);

	CString GetIniPath();
	void GetIniConfig();
	void SetIniConfig();
	int StringToHex(TCHAR* string, int nLength);
	void InitDlgItem();
	void SetRegsType();
	BOOL ReaData(int nIndex);
	BOOL WriteData(int nIndex);
	BOOL Updata2Ui(BYTE* pData,int nIndex,BOOL bIsCoil,int nDataType);
	BOOL GetDataFromUi(BYTE* pData,int nIndex,BOOL bIsCoil,int nDataType);


	void SetInfo(CString str);
	void SetWriteState(SoftElemType emRegsType, int nAddr, int bRet);
	void SetReadState(SoftElemType emRegsType, int nAddr, int bRet);

protected:
	CComboBox m_ComboxRegsType[10];
	int m_nAddr[10];
	int m_nLen[10];
	CString m_strData[10];
	CComboBox m_ComboxDataType[10];
	int m_nRegsType[10];
	int m_nDataType[10];
	byte m_DataBuf[10][256];
	BOOL m_bIsConnet;
	long m_AllTime;
public:
	afx_msg void OnBnClickedButtonReadData2();
	afx_msg void OnBnClickedButtonWrite2();
	afx_msg void OnBnClickedButtonReadData3();
	afx_msg void OnBnClickedButtonWrite3();
	afx_msg void OnBnClickedButtonReadData4();
	afx_msg void OnBnClickedButtonWrite4();
	afx_msg void OnBnClickedButtonReadData5();
	afx_msg void OnBnClickedButtonWrite5();
	afx_msg void OnBnClickedButtonReadData6();
	afx_msg void OnBnClickedButtonWrite6();
	afx_msg void OnBnClickedButtonReadData7();
	afx_msg void OnBnClickedButtonWrite7();
	afx_msg void OnBnClickedButtonReadData8();
	afx_msg void OnBnClickedButtonWrite8();
	afx_msg void OnBnClickedButtonReadData9();
	afx_msg void OnBnClickedButtonWrite9();
	afx_msg void OnBnClickedButtonReadData10();
	afx_msg void OnBnClickedButtonWrite10();
	afx_msg void OnBnClickedButtonReadData11();
	afx_msg void OnBnClickedButtonWrite11();
	afx_msg void OnBnClickedBtnFloat();
};
