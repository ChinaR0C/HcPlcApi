#include "StdAfx.h"
#include "Ini.h"

CIni::CIni(void)
{
}

CIni::CIni(CString &strFileName)
{
	m_strFileName = strFileName;
}

CIni::~CIni(void)
{
}

CString CIni::GetValue(const CString &strSection, const CString &strKey)
{
	TCHAR szBuf[MAX_PATH] = {0};	
	GetPrivateProfileString(strSection, strKey, _T(""), szBuf, MAX_PATH, m_strFileName);
	return szBuf;
}

BOOL CIni::SetValue(const CString &strSection, const CString &strKey, const CString &strValue)
{
	BOOL bRet;
	bRet = WritePrivateProfileString(strSection, strKey, strValue, m_strFileName);
	return bRet;
}

void CIni::SetFileName(CString &strFileName)
{
	m_strFileName = strFileName;
}

int CIni::GetInt(const CString &strSection, const CString &strKey)
{
	int nVal = GetPrivateProfileInt(strSection, strKey, 0, m_strFileName);
	return nVal;
}

BOOL CIni::SetInt(const CString &strSection, const CString &strKey, int nValue)
{
	CString text;
	text.Format(_T("%d"), nValue);

	BOOL bRet;
	bRet = WritePrivateProfileString(strSection, strKey, text, m_strFileName);
	return bRet;
}