/*
** Renegade for Vita port.
** Stand-in for BandTest.dll, which measured connection speed against
** Westwood's bandwidth test servers. Those servers are gone, so every check
** fails and the game falls back to the speed set in its options.
*/

#include <stddef.h>
#include "BandTest.h"

unsigned long Detect_Bandwidth(unsigned long, unsigned long, int, int &failure_code, unsigned long &downstream,
	unsigned long, BandtestSettingsStruct *, char *)
{
	failure_code = BANDTEST_NO_IP_DETECT;
	downstream = 0;
	return 0;
}
