/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** The small part of ATL (Microsoft's COM helper library) that WWOnline uses:
** the CComPtr smart pointer and connection-point helpers. There are no COM
** servers on these platforms, so CoCreateInstance always fails and the
** online services report themselves unavailable. Written for this port.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WW_ATLBASE_SHIM_H
#define WW_ATLBASE_SHIM_H

#include "objbase.h"

#define CLSCTX_INPROC_SERVER 0x1
#define CLSCTX_ALL           0x17
#define REGDB_E_CLASSNOTREG  ((HRESULT)0x80040154L)
#define CLASS_E_NOAGGREGATION ((HRESULT)0x80040110L)
#define CONNECT_E_NOCONNECTION ((HRESULT)0x80040200L)
#ifndef S_FALSE
#define S_FALSE ((HRESULT)1L)
#endif

static inline HRESULT CoCreateInstance(REFIID, IUnknown *, DWORD, REFIID, void **out)
{
	if (out) *out = NULL;
	return REGDB_E_CLASSNOTREG;
}

template <class T> class CComPtr {
public:
	T *p;
	CComPtr() : p(NULL) {}
	CComPtr(T *q) : p(q) { if (p) p->AddRef(); }
	CComPtr(const CComPtr &o) : p(o.p) { if (p) p->AddRef(); }
	~CComPtr() { if (p) p->Release(); }
	T *operator=(T *q) { if (q) q->AddRef(); if (p) p->Release(); p = q; return p; }
	T *operator=(const CComPtr &o) { return *this = o.p; }
	operator T *() const { return p; }
	T &operator*() const { return *p; }
	T **operator&() { return &p; }
	T *operator->() const { return p; }
	bool operator!() const { return p == NULL; }
	bool operator==(T *q) const { return p == q; }
	bool operator!=(T *q) const { return p != q; }
	void Release() { T *q = p; if (q) { p = NULL; q->Release(); } }
	void Attach(T *q) { if (p) p->Release(); p = q; }
	T *Detach() { T *q = p; p = NULL; return q; }
	HRESULT CoCreateInstance(REFIID clsid, IUnknown *outer = NULL, DWORD context = CLSCTX_ALL)
	{
		return ::CoCreateInstance(clsid, outer, context, clsid, (void **)&p);
	}
	/* Connection points never connect: online services are dormant. */
	HRESULT Advise(IUnknown *, REFIID, DWORD *cookie) { if (cookie) *cookie = 0; return CONNECT_E_NOCONNECTION; }
	template <class Q> HRESULT QueryInterface(Q **out) const
	{
		if (out) *out = NULL;
		return E_NOINTERFACE;
	}
};

static inline HRESULT AtlAdvise(IUnknown *, IUnknown *, REFIID, DWORD *cookie)
{
	if (cookie) *cookie = 0;
	return CONNECT_E_NOCONNECTION;
}
static inline HRESULT AtlUnadvise(IUnknown *, REFIID, DWORD) { return CONNECT_E_NOCONNECTION; }

#endif
