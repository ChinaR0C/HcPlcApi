#pragma once
#include <vector>
using namespace std;

class CIni
{
public:
	CIni(void);
	CIni(CString &strFileName);
	~CIni(void);

private:
	CString m_strFileName;

public:
	void SetFileName(CString &strFileName);

	CString GetValue(const CString &strSection, const CString &strKey);
	BOOL SetValue(const CString &strSection, const CString &strKey, const CString &strValue);
	
	int GetInt(const CString &strSection, const CString &strKey);
	BOOL SetInt(const CString &strSection, const CString &strKey, int nValue);	
};