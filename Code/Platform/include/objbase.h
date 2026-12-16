/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Minimal COM declarations for non-Windows builds: enough for the Direct3D 8
** interface headers and the engine's IUnknown-style reference counting.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_OBJBASE_SHIM_H
#define WW_OBJBASE_SHIM_H

#include "wwplatform.h"

typedef int WINBOOL;

/* Anonymous unions and structs (GCC supports them in C++). */
#define DUMMYUNIONNAME
#define DUMMYUNIONNAME2
#define DUMMYUNIONNAME3
#define DUMMYUNIONNAME4
#define DUMMYSTRUCTNAME
#define DUMMYSTRUCTNAME2
#define __MSABI_LONG(x) x##L

typedef struct _GUID {
	DWORD Data1;
	WORD  Data2;
	WORD  Data3;
	BYTE  Data4[8];
} GUID, IID, CLSID;
#ifdef __cplusplus
typedef const GUID &REFGUID;
typedef const IID &REFIID;
typedef const CLSID &REFCLSID;
#else
typedef const GUID *REFGUID;
typedef const IID *REFIID;
typedef const CLSID *REFCLSID;
#endif

#ifdef __cplusplus
#include <string.h>
static inline bool IsEqualGUID(const GUID &a, const GUID &b) { return memcmp(&a, &b, sizeof(GUID)) == 0; }
static inline bool operator==(const GUID &a, const GUID &b) { return IsEqualGUID(a, b); }
static inline bool operator!=(const GUID &a, const GUID &b) { return !IsEqualGUID(a, b); }
#define IsEqualIID IsEqualGUID
#endif
/* Nothing in the port looks GUIDs up by value, so declare them only. */
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8) \
	extern const GUID name

#define MAKE_HRESULT(sev, fac, code) \
	((HRESULT)(((unsigned long)(sev) << 31) | ((unsigned long)(fac) << 16) | ((unsigned long)(code))))
#define SEVERITY_SUCCESS 0
#define SEVERITY_ERROR   1
#define FACILITY_ITF     4
#ifndef S_OK
#define S_OK           ((HRESULT)0L)
#endif
#ifndef S_FALSE
#define S_FALSE        ((HRESULT)1L)
#endif
#ifndef E_FAIL
#define E_FAIL         ((HRESULT)0x80004005L)
#endif
#define E_NOINTERFACE  ((HRESULT)0x80004002L)
#define E_NOTIMPL      ((HRESULT)0x80004001L)
#define E_OUTOFMEMORY  ((HRESULT)0x8007000EL)
#define E_INVALIDARG   ((HRESULT)0x80070057L)

/* C++ COM interface macros: interfaces become abstract classes. */
#define interface struct
#define PURE = 0
#define THIS_
#define THIS void
#ifndef STDMETHODCALLTYPE
#define STDMETHODCALLTYPE
#endif
#define STDMETHOD(method)        virtual HRESULT method
#define STDMETHOD_(type, method) virtual type method
#define STDMETHODIMP             HRESULT
#define STDMETHODIMP_(type)      type
#define DECLARE_INTERFACE(iface)            interface iface
#define DECLARE_INTERFACE_(iface, baseiface) interface iface : public baseiface

struct IUnknown {
	virtual HRESULT QueryInterface(REFIID riid, void **object) = 0;
	virtual ULONG AddRef(void) = 0;
	virtual ULONG Release(void) = 0;
	virtual ~IUnknown() {}
};
typedef IUnknown *LPUNKNOWN;

struct IClassFactory : public IUnknown {
	virtual HRESULT CreateInstance(IUnknown *outer, REFIID riid, void **object) = 0;
	virtual HRESULT LockServer(BOOL lock) = 0;
};
#ifdef __cplusplus
extern "C" {
#endif
extern const IID IID_IUnknown;
extern const IID IID_IClassFactory;
#ifdef __cplusplus
}
#endif

/* Types used by D3D8 method signatures the engine never calls. */
typedef struct _RGNDATAHEADER { DWORD dwSize, iType, nCount, nRgnSize; RECT rcBound; } RGNDATAHEADER;
typedef struct _RGNDATA { RGNDATAHEADER rdh; char Buffer[1]; } RGNDATA;
typedef struct tagPALETTEENTRY { BYTE peRed, peGreen, peBlue, peFlags; } PALETTEENTRY;
typedef struct HMONITOR__ *HMONITOR;
typedef struct _LUID { DWORD LowPart; LONG HighPart; } LUID;

#ifdef __cplusplus
/* COM is never really started; nothing in the port creates COM objects. */
static inline HRESULT CoInitialize(void *) { return S_OK; }
static inline HRESULT CoInitializeEx(void *, DWORD) { return S_OK; }
static inline void CoUninitialize(void) { }
#endif
#endif
