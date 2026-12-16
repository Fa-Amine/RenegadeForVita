/*
** Renegade for Vita port.
** Do-nothing GameSpy query/reporting and CD-key auth, used when building with
** WW_NO_ONLINE_SERVICES. The GameSpy SDK is not in EA's release and the
** GameSpy master servers shut down in 2014, so these features stay dormant.
*/

#include "GameSpy_QnR.h"
#include "CDKeyAuth.h"
#include <string.h>

CGameSpyQnR GameSpyQnR;

const char *CGameSpyQnR::gamename = "ccrenegade";
const char *CGameSpyQnR::bname = "Port";
const int CGameSpyQnR::prodid = 0;
const int CGameSpyQnR::cdkey_id = 0;
const char *CGameSpyQnR::default_heartbeat_list = "";

CGameSpyQnR::CGameSpyQnR() : m_GSInit(FALSE), m_GSEnabled(FALSE), StartTime(0)
{
	memset(secret_key, 0, sizeof(secret_key));
	query_reporting_rec = 0;
}

CGameSpyQnR::~CGameSpyQnR() {}

void CGameSpyQnR::Init(void) { m_GSInit = FALSE; m_GSEnabled = FALSE; }
void CGameSpyQnR::LaunchArcade(void) {}
void CGameSpyQnR::TrackUsage(void) {}
void CGameSpyQnR::Shutdown(void) { m_GSInit = FALSE; }
void CGameSpyQnR::Think() {}
void CGameSpyQnR::DoGameStuff(void) {}
BOOL CGameSpyQnR::Parse_HeartBeat_List(const char *) { return FALSE; }

void CGameSpyQnR::basic_callback(char *outbuf, int maxlen) { if (outbuf && maxlen > 0) outbuf[0] = 0; }
void CGameSpyQnR::info_callback(char *outbuf, int maxlen) { if (outbuf && maxlen > 0) outbuf[0] = 0; }
void CGameSpyQnR::rules_callback(char *outbuf, int maxlen) { if (outbuf && maxlen > 0) outbuf[0] = 0; }
void CGameSpyQnR::players_callback(char *outbuf, int maxlen) { if (outbuf && maxlen > 0) outbuf[0] = 0; }

BOOL CGameSpyQnR::Append_InfoKey_Pair(char *, int, const char *, const char *) { return FALSE; }
BOOL CGameSpyQnR::Append_InfoKey_Pair(char *, int, const char *, const StringClass &) { return FALSE; }
BOOL CGameSpyQnR::Append_InfoKey_Pair(char *, int, const char *, const WideStringClass &) { return FALSE; }

/* CD-key checks: every player is accepted, nobody is ever kicked. */
void CCDKeyAuth::auth_callback(int, int, char *, void *) {}
void CCDKeyAuth::GetSerialNum(StringClass &serial) { serial = ""; }
void CCDKeyAuth::DisconnectUser(int) {}
void CCDKeyAuth::AuthenticateUser(int, ULONG, char *, char *) {}
char *CCDKeyAuth::GenChallenge(int nchars)
{
	static char buffer[64];
	if (nchars < 0) nchars = 0;
	if (nchars > 63) nchars = 63;
	for (int i = 0; i < nchars; i++) buffer[i] = 'a' + (i % 26);
	buffer[nchars] = 0;
	return buffer;
}
void CCDKeyAuth::AuthSerial(const char *, StringClass &resp) { resp = ""; }
