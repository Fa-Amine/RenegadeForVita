/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Stand-ins for Windows-only engine pieces that are left out of the build.
** Licensed under the GPL v3, like the rest of the source.
*/
#include "always.h"
#include "wwdebug.h"
#include "stackdump.h"

/* wwutil/stackdump.cpp walks the stack with imagehlp.dll. */
void cStackDump::Print_Call_Stack(void)
{
	WWDEBUG_SAY(("cStackDump::Print_Call_Stack: not available on this platform\n"));
}
