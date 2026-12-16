/* Shim <windows.h> for non-Windows builds. See wwplatform.h. */
#include "wwplatform.h"
#include "winuser.h"
/* COM basics, so headers that pull <rpc.h> into a namespace (WOLAPI.h inside
** namespace WOL) find them already defined at global scope. */
#include "objbase.h"
#include "rpcndr.h"
