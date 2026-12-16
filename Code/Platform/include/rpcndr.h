/* Shim <rpcndr.h> for non-Windows builds: the macros that MIDL-generated
** COM headers (such as Code/wolapi/WOLAPI.h) expect. Written for this port. */
#ifndef WW_RPCNDR_SHIM_H
#define WW_RPCNDR_SHIM_H
#include "objbase.h"

#define __RPCNDR_H_VERSION__ 475
#ifndef EXTERN_C
#ifdef __cplusplus
#define EXTERN_C extern "C"
#else
#define EXTERN_C extern
#endif
#endif
#define DECLSPEC_UUID(x)
#define MIDL_INTERFACE(x) struct
#define BEGIN_INTERFACE
#define END_INTERFACE
#define CONST_VTBL const
#define __RPC_FAR
#define __RPC_STUB
#define __RPC_USER
#define __RPC_API
#ifndef __MIDL_CONST
#define __MIDL_CONST const
#endif

/* Proxy/stub plumbing that the headers declare but nothing here calls. */
struct IRpcStubBuffer;
struct IRpcChannelBuffer;
typedef struct _RPC_MESSAGE *PRPC_MESSAGE;
typedef void *RPC_IF_HANDLE;
typedef unsigned char byte;
typedef unsigned char boolean;
typedef unsigned short *BSTR;

#endif
