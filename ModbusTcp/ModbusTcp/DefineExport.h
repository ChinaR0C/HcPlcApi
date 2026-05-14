#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifdef PUBLIC_EXPORT
#define MODBUS_TCP_DLL_EXPORT AFX_EXT_CLASS
#define MODBUS_TCP_DLL_FUNC_EXPORT __declspec( dllexport )
#else
#define MODBUS_TCP_DLL_EXPORT AFX_CLASS_IMPORT
#define MODBUS_TCP_DLL_FUNC_EXPORT __declspec( dllimport )
#endif
