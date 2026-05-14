
// SandarModbusDemoDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "SandarModbusDemo.h"
#include "SandarModbusDemoDlg.h"
#include "Ini.h"
#include "Hc_Modbus_Api.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


#define CLOSE_CONNET      _T("关闭连接")
#define OPEN_CONNET       _T("连接")
#define CONNET_ID         0//注意:要确保ID唯一性
#define CONNET_PORT       502//端口号
#define READ_TIMER        10//定时器ID
#define WRITE_TIMER       11//定时器ID
#define DEVICE_TYPE_AM600 0
#define DEVICE_TYPE_H3U   1
#define DEVICE_TYPE_H5U   2


// 用于应用程序“关于”菜单项的 CAboutDlg 对话框

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// 对话框数据
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 支持

// 实现
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()


// CSandarModbusDemoDlg 对话框




CSandarModbusDemoDlg::CSandarModbusDemoDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CSandarModbusDemoDlg::IDD, pParent)

{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	for (int i=0;i<10;i++)
	{
		m_nAddr[i]=(0+i);
		m_nLen[i]=(1);
		m_strData[i]=(_T(""));
		m_nRegsType[i]=(0);
		m_nDataType[i]=(0);
	}
	m_bIsConnet = FALSE;
}

void CSandarModbusDemoDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);


	//DDX_Text(pDX,IDC_EDIT_DATA10 , m_strData[9]);//
	for (int i=0;i<10;i++)
	{
		DDX_Control(pDX, IDC_COMBO_REGS_TYPE+i, m_ComboxRegsType[i]);
		DDX_Text(pDX, IDC_EDIT_ADDR+i, m_nAddr[i]);
		DDV_MinMaxInt(pDX, m_nAddr[i], 0, 65535);
		DDX_Text(pDX, IDC_EDIT_LEN+i, m_nLen[i]);
		DDV_MinMaxInt(pDX, m_nLen[i], 1, 500);
		DDX_Text(pDX, IDC_EDIT_DATA+i, m_strData[i]);
		DDX_Control(pDX, IDC_COMBO_DATA_TYPE+i, m_ComboxDataType[i]);
		DDX_CBIndex(pDX, IDC_COMBO_REGS_TYPE+i, m_nRegsType[i]);
		DDX_CBIndex(pDX, IDC_COMBO_DATA_TYPE+i, m_nDataType[i]);
	}
}

BEGIN_MESSAGE_MAP(CSandarModbusDemoDlg, CDialog)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	//}}AFX_MSG_MAP
	ON_CBN_SELENDCANCEL(IDC_COMBO_DEVICE_TYPE, &CSandarModbusDemoDlg::OnCbnSelendcancelComboDeviceType)
	ON_BN_CLICKED(IDC_BUTTON_CONNETION, &CSandarModbusDemoDlg::OnBnClickedButtonConnetion)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA, &CSandarModbusDemoDlg::OnBnClickedButtonReadData)
	ON_BN_CLICKED(IDC_BUTTON_WRITE, &CSandarModbusDemoDlg::OnBnClickedButtonWrite)
	ON_CBN_SELCHANGE(IDC_COMBO_DEVICE_TYPE, &CSandarModbusDemoDlg::OnCbnSelchangeComboDeviceType)

	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE,   &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE2,  &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType2)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE3,  &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType3)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE4,  &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType4)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE5,  &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType5)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE6,  &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType6)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE7,  &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType7)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE8,  &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType8)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE9,  &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType9)
	ON_CBN_SELCHANGE(IDC_COMBO_DATA_TYPE10, &CSandarModbusDemoDlg::OnCbnSelchangeComboDataType10)
	ON_WM_TIMER()
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA2, &CSandarModbusDemoDlg::OnBnClickedButtonReadData2)
	ON_BN_CLICKED(IDC_BUTTON_WRITE2, &CSandarModbusDemoDlg::OnBnClickedButtonWrite2)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA3, &CSandarModbusDemoDlg::OnBnClickedButtonReadData3)
	ON_BN_CLICKED(IDC_BUTTON_WRITE3, &CSandarModbusDemoDlg::OnBnClickedButtonWrite3)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA4, &CSandarModbusDemoDlg::OnBnClickedButtonReadData4)
	ON_BN_CLICKED(IDC_BUTTON_WRITE4, &CSandarModbusDemoDlg::OnBnClickedButtonWrite4)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA5, &CSandarModbusDemoDlg::OnBnClickedButtonReadData5)
	ON_BN_CLICKED(IDC_BUTTON_WRITE5, &CSandarModbusDemoDlg::OnBnClickedButtonWrite5)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA6, &CSandarModbusDemoDlg::OnBnClickedButtonReadData6)
	ON_BN_CLICKED(IDC_BUTTON_WRITE6, &CSandarModbusDemoDlg::OnBnClickedButtonWrite6)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA7, &CSandarModbusDemoDlg::OnBnClickedButtonReadData7)
	ON_BN_CLICKED(IDC_BUTTON_WRITE7, &CSandarModbusDemoDlg::OnBnClickedButtonWrite7)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA8, &CSandarModbusDemoDlg::OnBnClickedButtonReadData8)
	ON_BN_CLICKED(IDC_BUTTON_WRITE8, &CSandarModbusDemoDlg::OnBnClickedButtonWrite8)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA9, &CSandarModbusDemoDlg::OnBnClickedButtonReadData9)
	ON_BN_CLICKED(IDC_BUTTON_WRITE9, &CSandarModbusDemoDlg::OnBnClickedButtonWrite9)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA10, &CSandarModbusDemoDlg::OnBnClickedButtonReadData10)
	ON_BN_CLICKED(IDC_BUTTON_WRITE10, &CSandarModbusDemoDlg::OnBnClickedButtonWrite10)
	ON_BN_CLICKED(IDC_BUTTON_READ_DATA11, &CSandarModbusDemoDlg::OnBnClickedButtonReadData11)
	ON_BN_CLICKED(IDC_BUTTON_WRITE11, &CSandarModbusDemoDlg::OnBnClickedButtonWrite11)
	ON_BN_CLICKED(IDC_BTN_FLOAT, &CSandarModbusDemoDlg::OnBnClickedBtnFloat)
END_MESSAGE_MAP()


// CSandarModbusDemoDlg 消息处理程序

BOOL CSandarModbusDemoDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// 将“关于...”菜单项添加到系统菜单中。

	// IDM_ABOUTBOX 必须在系统命令范围内。
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 设置此对话框的图标。当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	// TODO: 在此添加额外的初始化代码
	InitDlgItem();
	GetIniConfig();
	
	SetRegsType();

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

void CSandarModbusDemoDlg::InitDlgItem()
{
	CComboBox* pCombox = (CComboBox*)GetDlgItem(IDC_COMBO_DEVICE_TYPE);
	int i=0;
	while (!g_DeviceType[i].IsEmpty())
	{
		pCombox->AddString(g_DeviceType[i++]);
	}
	pCombox->SetCurSel(0);

	for (int i=0;i<10;i++)
	{
		int n=0;
		while (!g_DeviceType[n].IsEmpty())
		{
			m_ComboxDataType[i].AddString(g_DataType[n++]);
		}
		m_ComboxDataType[i].SetCurSel(0);
	}

}

void CSandarModbusDemoDlg::SetRegsType()
{
	//删除原来的
	for (int i=0;i<10;i++)
	{
		while (m_ComboxRegsType[i].GetCount( ))
		{
			m_ComboxRegsType[i].DeleteString(0);
		}
	}

	CComboBox* pCombox = (CComboBox*)GetDlgItem(IDC_COMBO_DEVICE_TYPE);
	CString* pStr = NULL; 
	if (0==pCombox->GetCurSel())
	{
		pStr = g_Am600Regs;
	} 
	else if(1==pCombox->GetCurSel())
	{
		pStr = g_H3uRegs;
	}
	else if(2==pCombox->GetCurSel())
	{
		pStr=g_H5uRegs;
	}
	//根据设备类型添加寄存器
	for (int i=0;i<10;i++)
	{
		int n=0;
		while (!pStr[n].IsEmpty())
		{
			m_ComboxRegsType[i].AddString(pStr[n++]);
		}
		m_ComboxRegsType[i].SetCurSel(0);
	}
}

void CSandarModbusDemoDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CSandarModbusDemoDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CSandarModbusDemoDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CSandarModbusDemoDlg::OnCbnSelendcancelComboDeviceType()
{
	// TODO: 在此添加控件通知处理程序代码


}
void CSandarModbusDemoDlg::OnBnClickedButtonConnetion()
{
	// TODO: 在此添加控件通知处理程序代码
	CString strConnet;
	GetDlgItem(IDC_BUTTON_CONNETION)->GetWindowText(strConnet);
	if (m_bIsConnet)
	{
		Exit_ETH(CONNET_ID);
		m_bIsConnet = FALSE;
		this->SetDlgItemText(IDC_BUTTON_CONNETION,OPEN_CONNET);
		this->SetDlgItemText(IDC_STATIC_CONNET_STATE,_T("未连接"));
		GetDlgItem(IDC_COMBO_DEVICE_TYPE)->EnableWindow(TRUE);
		GetDlgItem(IDC_IPADDRESS)->EnableWindow(TRUE);

		SetInfo(_T("关闭连接!"));
		return;
	}

	//获得IP地址
	BYTE nField0,nField1,nField2,nField3;
	CIPAddressCtrl* pIPAddressCtrl = ((CIPAddressCtrl*)GetDlgItem(IDC_IPADDRESS));
	pIPAddressCtrl->GetAddress(nField0,nField1,nField2,nField3);
	char sIp[16]={0};
	sprintf_s(sIp,16,"%d.%d.%d.%d",nField0,nField1,nField2,nField3);

	int bConNet = Init_ETH_String(sIp,CONNET_ID,CONNET_PORT);

	if (bConNet)
	{
		this->SetDlgItemText(IDC_BUTTON_CONNETION,CLOSE_CONNET);
		this->SetDlgItemText(IDC_STATIC_CONNET_STATE,_T("已连接"));
		m_bIsConnet = TRUE;
		GetDlgItem(IDC_COMBO_DEVICE_TYPE)->EnableWindow(FALSE);
		GetDlgItem(IDC_IPADDRESS)->EnableWindow(FALSE);
		SetInfo(_T("连接成功!"));
	}
	else 
	{
		m_bIsConnet = FALSE;
		SetInfo(_T("连接失败!"));
	}

	SetIniConfig();
}

void CSandarModbusDemoDlg::OnBnClickedButtonAddRow()
{
	// TODO: 在此添加控件通知处理程序代码
}


void CSandarModbusDemoDlg::OnBnClickedButtonDeleteRow()
{
	// TODO: 在此添加控件通知处理程序代码
}


void CSandarModbusDemoDlg::OnBnClickedButtonReadData()
{
	// TODO: 在此添加控件通知处理程序代码
	this->SetTimer(READ_TIMER,10,NULL);
}



void CSandarModbusDemoDlg::SetInfo(CString str)
{
	CEdit* pEdit = (CEdit*)GetDlgItem(IDC_EDIT_STATE);

	int   nLen=pEdit->GetWindowTextLength();//获取控件中内容的大小
	pEdit->SetSel (nLen,   nLen);           //将光标位置跳刀最后一个字符
	pEdit->ReplaceSel(str);                 //继续写入内容
	pEdit->ReplaceSel(_T("\r\n"));          //继续写入内容
}

BOOL CSandarModbusDemoDlg::Updata2Ui(BYTE* pData,int nIndex,BOOL bIsCoil,int nDataType)
{
	CString strData = _T("");
	//更新数据到界面
	if (0==nDataType)
	{
		//十六进制
		for (int i=0;i<m_nLen[nIndex];i++)
		{
			CString str;
			if (bIsCoil)
			{
				str.Format(_T("%X "),*pData);
				pData+=1;
			} 
			else
			{
				str.Format(_T("%04X "),*((WORD*)pData));
				pData+=2;
			}
			strData += str;
		}
	} 
	else if(1==nDataType)
	{
		//十进制
		for (int i=0;i<m_nLen[nIndex];i++)
		{	
			CString str;
			if (bIsCoil)
			{
				str.Format(_T("%d "),*pData);
				pData+=1;
			} 
			else
			{
				str.Format(_T("%d "),*((WORD*)pData));
				pData+=2;
			}
			strData += str;
		}
	}
	else if(2==nDataType)
	{
		for (int i=0;i<m_nLen[nIndex];i=i+2)
		{	
			CString str;
			str.Format(_T("%lf "),*((float*)pData));
			pData+=4;
			strData += str;
		}
	}

	m_strData[nIndex] = strData;
	UpdateData(FALSE);

	return TRUE;
}

BOOL CSandarModbusDemoDlg::GetDataFromUi(BYTE* pData,int nIndex,BOOL bIsCoil,int nDataType)
{
	UpdateData(TRUE);
	CString strData = m_strData[nIndex];
	if (strData.IsEmpty())
	{
		return FALSE;
	}
	strData += _T(' ');

	//获得发送的数据
	BYTE* p = pData;
	ZeroMemory(p,m_nLen[nIndex]);
	int nBit = 0;
	for (int i=0;i<m_nLen[nIndex];i++)
	{
		CString str = strData.Mid(0,strData.Find(_T(' ')));
		strData = strData.Right(strData.GetLength()-str.GetLength()-1);
		int nData;
		if (0==nDataType)
		{
			nData = StringToHex(str.GetBuffer(),str.GetLength());
		} 
		else if (1==nDataType)
		{
			nData = _ttoi(str.GetBuffer());
		}
		else if(2==nDataType)//浮点数
		{
			*((float*)p) = (float)_tstof(str.GetBuffer());
			p+=4;
			continue;
		}

		if (bIsCoil)
		{
			*p=(BYTE)nData;
			p++;
		} 
		else
		{
			*((WORD*)p) = (WORD)nData;
			p+=2;
		}
	}

	return TRUE;
}

void CSandarModbusDemoDlg::SetWriteState(SoftElemType emRegsType, int nAddr, int bRet)
{
	CString str = _T("");
	switch (emRegsType)
	{
		break;
	case ELEM_QX:     //QX元件
		{
			str.Format(_T("写元件QX%d"),nAddr);
		}
		break;
	case ELEM_MW:     //MW元件
		{
			str.Format(_T("写元件MW%d"),nAddr);
		}
		break;
	case ELEM_X:		 //X元件(对应QX200~QX300)
		{
			str.Format(_T("写元件X%d"),nAddr);
		}
		break;
	case ELEM_Y:		 //Y元件(对应QX300~QX400)
		{
			str.Format(_T("写元件Y%d"),nAddr);
		}
		break;
		//H3U
	case REGI_H3U_Y:       //Y元件的定义	
		{
			str.Format(_T("写元件Y%d"),nAddr);
		}
		break;
	case REGI_H3U_X:		//X元件的定义	
		{
			str.Format(_T("写元件X%d"),nAddr);
		}
		break;						
	case REGI_H3U_S:		//S元件的定义
		{
			str.Format(_T("写元件S%d"),nAddr);
		}
		break;				
	case REGI_H3U_M:		//M元件的定义
		{
			str.Format(_T("写元件M%d"),nAddr);
		}
		break;							
	case REGI_H3U_TB:		//T位元件的定义	
		{
			str.Format(_T("写元件TB%d"),nAddr);
		}
		break;			
	case REGI_H3U_TW:		//T字元件的定义	
		{
			str.Format(_T("写元件TW%d"),nAddr);
		}
		break;			
	case REGI_H3U_CB:		//C位元件的定义	
		{
			str.Format(_T("写元件CB%d"),nAddr);
		}
		break;			
	case REGI_H3U_CW:		//C字元件的定义	
		{
			str.Format(_T("写元件CW%d"),nAddr);
		}
		break;			
	case REGI_H3U_DW:		//D字元件的定义	
		{
			str.Format(_T("写元件DW%d"),nAddr);
		}
		break;			
	case REGI_H3U_CW2:    //C双字元件的定义
		{
			str.Format(_T("写元件CW2 %d"),nAddr);
		}
		break;
	case REGI_H3U_SM:		//SM
		{
			str.Format(_T("写元件SM%d"),nAddr);
		}
		break;
	case REGI_H3U_SD:		//
		{
			str.Format(_T("写元件SD%d"),nAddr);
		}
		break;
	case REGI_H3U_R:	//
		{
			str.Format(_T("写元件R%d"),nAddr);
		}
		break;
	case REGI_H5U_Y:	//
		{
			str.Format(_T("写元件Y%d"),nAddr);
		}
		break;
	case REGI_H5U_X:	//
		{
			str.Format(_T("写元件X%d"),nAddr);
		}
		break;
	case REGI_H5U_S:	//
		{
			str.Format(_T("写元件S%d"),nAddr);
		}
		break;
	case REGI_H5U_M:	//
		{
			str.Format(_T("写元件M%d"),nAddr);
		}
		break;
	case REGI_H5U_B:	//
		{
			str.Format(_T("写元件B%d"),nAddr);
		}
		break;
	case REGI_H5U_D:	//
		{
			str.Format(_T("写元件D%d"),nAddr);
		}
		break;
	case REGI_H5U_R:	//
		{
			str.Format(_T("写元件R%d"),nAddr);
		}
		break;
	default:
		{

		}
	};

	if (bRet)
	{
		str += _T("成功");
	} 
	else
	{
		str += _T("失败");
	}

	SetInfo(str);
}




void CSandarModbusDemoDlg::SetReadState(SoftElemType emRegsType, int nAddr, int bRet)
{
	CString str = _T("");
	switch (emRegsType)
	{
		break;
	case ELEM_QX:     //QX元件
		{
			str.Format(_T("读元件QX%d"),nAddr);
		}
		break;
	case ELEM_MW:     //MW元件
		{
			str.Format(_T("读元件MW%d"),nAddr);
		}
		break;
	case ELEM_X:		 //X元件(对应QX200~QX300)
		{
			str.Format(_T("读元件X%d"),nAddr);
		}
		break;
	case ELEM_Y:		 //Y元件(对应QX300~QX400)
		{
			str.Format(_T("读元件Y%d"),nAddr);
		}
		break;
		//H3U
	case REGI_H3U_Y:       //Y元件的定义	
		{
			str.Format(_T("读元件Y%d"),nAddr);
		}
		break;
	case REGI_H3U_X:		//X元件的定义	
		{
			str.Format(_T("读元件X%d"),nAddr);
		}
		break;						
	case REGI_H3U_S:		//S元件的定义
		{
			str.Format(_T("读元件S%d"),nAddr);
		}
		break;				
	case REGI_H3U_M:		//M元件的定义
		{
			str.Format(_T("读元件M%d"),nAddr);
		}
		break;							
	case REGI_H3U_TB:		//T位元件的定义	
		{
			str.Format(_T("读元件TB%d"),nAddr);
		}
		break;			
	case REGI_H3U_TW:		//T字元件的定义	
		{
			str.Format(_T("读元件TW%d"),nAddr);
		}
		break;			
	case REGI_H3U_CB:		//C位元件的定义	
		{
			str.Format(_T("读元件CB%d"),nAddr);
		}
		break;			
	case REGI_H3U_CW:		//C字元件的定义	
		{
			str.Format(_T("读元件CW%d"),nAddr);
		}
		break;			
	case REGI_H3U_DW:		//D字元件的定义	
		{
			str.Format(_T("读元件DW%d"),nAddr);
		}
		break;			
	case REGI_H3U_CW2:    //C双字元件的定义
		{
			str.Format(_T("读元件CW2 %d"),nAddr);
		}
		break;
	case REGI_H3U_SM:		//SM
		{
			str.Format(_T("读元件SM%d"),nAddr);
		}
		break;
	case REGI_H3U_SD:		//
		{
			str.Format(_T("读元件SD%d"),nAddr);
		}
		break;
	case REGI_H3U_R:	//
		{
			str.Format(_T("读元件R%d"),nAddr);
		}
		break;
	default:
		{

		}
	};

	if (bRet)
	{
		str += _T("成功");
	} 
	else
	{
		str += _T("失败");
	}

	SetInfo(str);
}


BOOL CSandarModbusDemoDlg::WriteData(int nIndex)
{
	BYTE* pData = &(m_DataBuf[nIndex][0]);

	BYTE dataBuf2[800];
	BYTE *pData3=&dataBuf2[0];
	ZeroMemory(pData3,800);

	//获得设备类型
	CComboBox* pComboxDeviceType = (CComboBox*)GetDlgItem(IDC_COMBO_DEVICE_TYPE);
	int nDeviceType = pComboxDeviceType->GetCurSel();
	//获得元件类型
	int nRegsIndex = m_ComboxRegsType[nIndex].GetCurSel();
	SoftElemType emRegsType;
	if (DEVICE_TYPE_AM600==nDeviceType)
	{
		emRegsType = (SoftElemType)nRegsIndex;
	} 
	else if (DEVICE_TYPE_H3U==nDeviceType)
	{
		emRegsType = (SoftElemType)(nRegsIndex + REGI_H3U_Y);
	}
	else if (DEVICE_TYPE_H5U==nDeviceType)
	{
		emRegsType = (SoftElemType)(nRegsIndex + REGI_H5U_Y);
	}
	//获得数据类型
	int nDataType = m_ComboxDataType[nIndex].GetCurSel();
	BOOL bIsCoil = FALSE;
	if(DEVICE_TYPE_AM600==nDeviceType
		&&ELEM_QX==emRegsType
		)
	{
		bIsCoil = TRUE;
	}
	else if(DEVICE_TYPE_H3U==nDeviceType)
	{
		if(0==g_dwH3uReadAddr[nRegsIndex].dwAddrType)
		{
			bIsCoil = TRUE;
		}
	}
	else if(DEVICE_TYPE_H5U==nDeviceType)
	{
		if(0==g_dwH5uReadAddr[nRegsIndex].dwAddrType)
		{
			bIsCoil = TRUE;
		}
	}

	//获得要写的数据
	if(!GetDataFromUi(pData3, nIndex,bIsCoil,nDataType))//pData
	{
		return FALSE;
	}

	//调用api发送数据
	int bRet = 0;
	if (DEVICE_TYPE_AM600==nDeviceType)
	{
		//读取Api获得数据
		bRet = Am600_Write_Soft_Elem(emRegsType,m_nAddr[nIndex],m_nLen[nIndex],pData,CONNET_ID);

	} 
	else if (DEVICE_TYPE_H3U==nDeviceType)
	{
		//读取Api获得数据
		bRet = H3u_Write_Soft_Elem(emRegsType,m_nAddr[nIndex],m_nLen[nIndex],pData,CONNET_ID);
	}
	else if (DEVICE_TYPE_H5U==nDeviceType)
	{
		//读取Api获得数据
		//bRet = H5u_Write_Soft_Elem(emRegsType,m_nAddr[nIndex],m_nLen[nIndex],pData,CONNET_ID);
		bRet = H5u_Write_Device_Block(emRegsType,m_nAddr[nIndex],m_nLen[nIndex],pData3,CONNET_ID);
	}

	SetWriteState(emRegsType,m_nAddr[nIndex],bRet);


	return bRet;
}

BOOL CSandarModbusDemoDlg::ReaData(int nIndex)
{
	UpdateData(TRUE);
	if (!m_bIsConnet)
	{
		OnBnClickedButtonConnetion();
	}
	if (!m_bIsConnet)
	{
		return FALSE;
	}

	//获得设备类型
	CComboBox* pComboxDeviceType = (CComboBox*)GetDlgItem(IDC_COMBO_DEVICE_TYPE);
	int nDeviceType = pComboxDeviceType->GetCurSel();

	//获得寄存器类型
	int nRegsIndex = m_ComboxRegsType[nIndex].GetCurSel();
	SoftElemType emRegsType;
	BYTE* pData = &m_DataBuf[nIndex][0];
	ZeroMemory(pData,256);

	BYTE dataBuf2[800];
	BYTE *pData2=&dataBuf2[0];
	ZeroMemory(pData2,800);

	int bRet = 0;
	if (DEVICE_TYPE_AM600==nDeviceType)
	{
		emRegsType = (SoftElemType)nRegsIndex;
		//读取Api获得数据
		bRet = Am600_Read_Soft_Elem(emRegsType,m_nAddr[nIndex],m_nLen[nIndex],pData,CONNET_ID);

	} 
	else if (DEVICE_TYPE_H3U==nDeviceType)
	{
		emRegsType = (SoftElemType)(nRegsIndex + REGI_H3U_Y);

		//读取Api获得数据
		bRet = H3u_Read_Soft_Elem(emRegsType,m_nAddr[nIndex],m_nLen[nIndex],pData,CONNET_ID);
	}
	//5u程序
	else if (DEVICE_TYPE_H5U==nDeviceType)
	{
		emRegsType = (SoftElemType)(nRegsIndex + REGI_H5U_Y);

		//读取Api获得数据
		long t1=GetTickCount();
		//bRet = H5u_Read_Soft_Elem(emRegsType,m_nAddr[nIndex],m_nLen[nIndex],pData,CONNET_ID);
		bRet = H5u_Read_Device_Block(emRegsType,m_nAddr[nIndex],m_nLen[nIndex],pData2,CONNET_ID);
		long t2=GetTickCount();
		m_AllTime=m_AllTime+t2-t1;
	}
	

	if (!bRet)
	{
		return FALSE;
	}

	//获得数据类型
	int nDataType = m_ComboxDataType[nIndex].GetCurSel();
	BOOL bIsCoil = FALSE;
	if(DEVICE_TYPE_AM600==nDeviceType
		&&ELEM_QX==emRegsType
		)
	{
		bIsCoil = TRUE;
	}
	else if(DEVICE_TYPE_H3U==nDeviceType)
	{
		if(0==g_dwH3uReadAddr[nRegsIndex].dwAddrType)
		{
			bIsCoil = TRUE;
		}
	}
	else if(DEVICE_TYPE_H5U==nDeviceType)
	{
		if(0==g_dwH5uReadAddr[nRegsIndex].dwAddrType)
		{
			bIsCoil = TRUE;
		}
	}
	//将数据更新到界面
	//Updata2Ui(pData,nIndex,bIsCoil,nDataType);
	Updata2Ui(pData2,nIndex,bIsCoil,nDataType);

	return TRUE;
}


void CSandarModbusDemoDlg::OnBnClickedButtonWrite()
{
	// TODO: 在此添加控件通知处理程序代码
	this->SetTimer(WRITE_TIMER,1,NULL);

}

void CSandarModbusDemoDlg::GetIniConfig()
{
	CString strFileName = GetIniPath();
	CIni ini(strFileName);
	int nType=ini.GetInt(_T("DeviceType"),_T("Type"));
	((CComboBox*)GetDlgItem(IDC_COMBO_DEVICE_TYPE))->SetCurSel(nType);

	BYTE nField0,nField1,nField2,nField3;
	nField0=ini.GetInt(_T("IPAddr"),_T("nField0"));
	nField1=ini.GetInt(_T("IPAddr"),_T("nField1"));
	nField2=ini.GetInt(_T("IPAddr"),_T("nField2"));
	nField3=ini.GetInt(_T("IPAddr"),_T("nField3"));

	CIPAddressCtrl* pIPAddressCtrl = ((CIPAddressCtrl*)GetDlgItem(IDC_IPADDRESS));
	pIPAddressCtrl->SetAddress(nField0,nField1,nField2,nField3);
}

void CSandarModbusDemoDlg::SetIniConfig()
{
	CString strFileName = GetIniPath();
	CIni ini(strFileName);
	ini.SetInt(_T("DeviceType"),_T("Type"),((CComboBox*)GetDlgItem(IDC_COMBO_DEVICE_TYPE))->GetCurSel());

	BYTE nField0,nField1,nField2,nField3;
	CIPAddressCtrl* pIPAddressCtrl = ((CIPAddressCtrl*)GetDlgItem(IDC_IPADDRESS));
	pIPAddressCtrl->GetAddress(nField0,nField1,nField2,nField3);
	ini.SetInt(_T("IPAddr"),_T("nField0"),nField0);
	ini.SetInt(_T("IPAddr"),_T("nField1"),nField1);
	ini.SetInt(_T("IPAddr"),_T("nField2"),nField2);
	ini.SetInt(_T("IPAddr"),_T("nField3"),nField3);
}


CString CSandarModbusDemoDlg::GetIniPath()
{
	TCHAR szbufPath[MAX_PATH] = TEXT("");  

	TCHAR szLongPath[MAX_PATH] = TEXT("");  

	::GetModuleFileName(NULL,szbufPath, MAX_PATH);  
	::GetLongPathName(szbufPath,szLongPath,MAX_PATH);  

	LPCTSTR lpTemp = _tcsrchr(szLongPath, '\\');   
	*_tcsstr(szLongPath,lpTemp)= 0;  

	CString strRet = szLongPath;
	strRet +=  _T("\\config.ini");

	return strRet;
}
void CSandarModbusDemoDlg::OnCbnSelchangeComboDeviceType()
{
	// TODO: 在此添加控件通知处理程序代码
	SetRegsType();
}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType()
{
	// TODO: 在此添加控件通知处理程序代码

}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType2()
{
	// TODO: 在此添加控件通知处理程序代码

}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType3()
{
	// TODO: 在此添加控件通知处理程序代码

}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType4()
{
	// TODO: 在此添加控件通知处理程序代码

}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType5()
{
	// TODO: 在此添加控件通知处理程序代码

}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType6()
{
	// TODO: 在此添加控件通知处理程序代码

}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType7()
{
	// TODO: 在此添加控件通知处理程序代码

}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType8()
{
	// TODO: 在此添加控件通知处理程序代码

}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType9()
{
	// TODO: 在此添加控件通知处理程序代码

}

void CSandarModbusDemoDlg::OnCbnSelchangeComboDataType10()
{
	// TODO: 在此添加控件通知处理程序代码

}




/************************************************************************/
/* Description:将16进制的字符串转化为整数
/* Input: 
/* Return:
/* Others:
/************************************************************************/
int CSandarModbusDemoDlg::StringToHex(TCHAR* string, int nLength)
{
	ASSERT(string);
	if (string == NULL)
	{
		return 0;
	}

	int nResult = 0;
	int nByteValue = 0;

	for (int i=0; i<nLength; i++)
	{
		if (string[i] >= 0x30 && string[i] <= 0x39)
		{
			nByteValue = string[i] - 0x30;
		}
		else if (string[i] >= 0x41 && string[i] <= 0x46)
		{
			nByteValue = 0x0A + string[i] - 0x41;
		}
		else if (string[i] >= 0x61 && string[i] <= 0x66)
		{
			nByteValue = 0x0A + string[i] - 0x61;
		}
		else
		{
			nByteValue = 0;
		}

		nResult = (nResult << (4)) + nByteValue;
	}

	return nResult;
}

void CSandarModbusDemoDlg::OnTimer(UINT_PTR nIDEvent)
{
	// TODO: 在此添加消息处理程序代码和/或调用默认值
	if (READ_TIMER==nIDEvent)
	{
		KillTimer(nIDEvent);//定时器只运行一次

		//for (int i=0;i<10;i++)
		//{
		//	ReaData(i);
		//}

		for (int n=0;n<10;n++)
		{
			for (int i=0;i<10;i++)
			{
				DWORD dwTick = GetTickCount();

				ReaData(i);
				CString str;
				str.Format(_T("%d"),GetTickCount()-dwTick);
				SetInfo(str);

			}
		}
	} 
	else if(WRITE_TIMER==nIDEvent)
	{
		KillTimer(nIDEvent);//定时器只运行一次

		for (int i=0;i<10;i++)
		{
			WriteData(i);
		}
	}

	CDialog::OnTimer(nIDEvent);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData2()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(0);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite2()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(0);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData3()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(1);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite3()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(1);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData4()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(2);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite4()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(2);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData5()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(3);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite5()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(3);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData6()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(4);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite6()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(4);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData7()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(5);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite7()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(5);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData8()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(6);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite8()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(6);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData9()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(7);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite9()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(7);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData10()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(8);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite10()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(8);
}

void CSandarModbusDemoDlg::OnBnClickedButtonReadData11()
{
	// TODO: 在此添加控件通知处理程序代码
	ReaData(9);
}

void CSandarModbusDemoDlg::OnBnClickedButtonWrite11()
{
	// TODO: 在此添加控件通知处理程序代码
	WriteData(9);
}


void CSandarModbusDemoDlg::OnBnClickedBtnFloat()
{
	// TODO: 在此添加控件通知处理程序代码
	CString strResult;
	m_AllTime=0;
	for(int i=0;i<1000;i++)
	{
		BOOL b=	ReaData(0);
		CString temp;
		temp.Format(_T("%d "),b);
		strResult=strResult+temp;
	}
	SetInfo(strResult);
	CString strTime;
	strTime.Format(_T("读取1000次运行时间为：%d"),m_AllTime);
	SetInfo(strTime);
}
