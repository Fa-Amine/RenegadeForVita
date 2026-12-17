/*
** Command & Conquer Renegade(tm) - Vita / Linux port
** Winsock compatibility on top of BSD sockets (Linux, and the Vita through
** VitaSDK's socket layer). Included by the shim <winsock.h>/<winsock2.h>.
** Licensed under the GPL v3, like the rest of the source.
*/
#ifndef WWSOCKET_H
#define WWSOCKET_H

#include "wwplatform.h"
#include <sys/types.h>
#include <sys/socket.h>
#ifndef __vita__
#include <sys/ioctl.h>
#endif
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

typedef int SOCKET;
#define INVALID_SOCKET  (-1)
#define SOCKET_ERROR    (-1)
#define SD_RECEIVE      SHUT_RD
#define SD_SEND         SHUT_WR
#define SD_BOTH         SHUT_RDWR
#ifndef INADDR_NONE
#define INADDR_NONE     0xffffffff
#endif

/*
** Windows' in_addr has an S_un union with byte and word views; code uses
** addr.S_un.S_addr and addr.S_un.S_un_b.s_b1..s_b4. Use our own struct with
** the same layout and convert at the socket calls (it is binary-compatible
** with struct in_addr).
*/
typedef struct ww_in_addr {
	union {
		union {
			struct { unsigned char s_b1, s_b2, s_b3, s_b4; } S_un_b;
			struct { unsigned short s_w1, s_w2; } S_un_w;
			uint32_t S_addr;
		} S_un;
		uint32_t s_addr;	/* Windows defines s_addr as S_un.S_addr */
	};
} IN_ADDR, *LPIN_ADDR;

/* sockaddr_in with a Windows-style sin_addr. Same layout as the system one. */
typedef struct ww_sockaddr_in {
	sa_family_t    sin_family;
	unsigned short sin_port;
	IN_ADDR        sin_addr;
	char           sin_zero[8];
} SOCKADDR_IN, *LPSOCKADDR_IN, *PSOCKADDR_IN;

/* Engine code that says "sockaddr_in" or "in_addr" means the Windows-style
** structs above (same layout as the system ones). The system headers are
** already included, so their declarations are not affected. */
#define sockaddr_in ww_sockaddr_in

typedef struct sockaddr  SOCKADDR, *LPSOCKADDR, *PSOCKADDR;
typedef struct hostent   HOSTENT, *LPHOSTENT;
typedef struct linger    LINGER;

/* Startup / cleanup are no-ops; the network is ready as soon as the process
** runs (on the Vita the net module is initialised by the platform startup). */
typedef struct WSAData {
	WORD wVersion;
	WORD wHighVersion;
	char szDescription[257];
	char szSystemStatus[129];
	unsigned short iMaxSockets;
	unsigned short iMaxUdpDg;
	char *lpVendorInfo;
} WSADATA, *LPWSADATA;

#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))

static inline int WSAStartup(WORD version, WSADATA *data)
{
	if (data) {
		memset(data, 0, sizeof(*data));
		data->wVersion = data->wHighVersion = version;
		data->iMaxSockets = 256;
		data->iMaxUdpDg = 65467;
	}
	return 0;
}
static inline int  WSACleanup(void) { return 0; }
static inline int  WSAGetLastError(void) { return errno; }
static inline void WSASetLastError(int e) { errno = e; }

static inline int closesocket(SOCKET s) { return close(s); }

#ifdef __vita__
/* No ioctl on the Vita: give the two Winsock requests the game uses their
** Linux numbers; ioctlsocket below handles both itself. */
#ifndef FIONBIO
#define FIONBIO  0x5421
#endif
#ifndef FIONREAD
#define FIONREAD 0x541B
#endif
#endif

static inline int ioctlsocket(SOCKET s, long cmd, unsigned long *arg)
{
	if (cmd == (long)FIONBIO) {
		int flags = fcntl(s, F_GETFL, 0);
		if (flags < 0) return SOCKET_ERROR;
		flags = *arg ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK);
		return fcntl(s, F_SETFL, flags) < 0 ? SOCKET_ERROR : 0;
	}
#ifdef __vita__
	/* The Vita has no ioctl. FIONREAD is only used to ask "is a packet
	** waiting?", so peek without waiting and report a non-zero count. */
	if (cmd == (long)FIONREAD) {
		char probe[4];
		int n = recv(s, probe, sizeof(probe), MSG_PEEK | MSG_DONTWAIT);
		*arg = n > 0 ? (unsigned long)n : 0;
		return 0;
	}
	errno = EINVAL;
	return SOCKET_ERROR;
#else
	int v = (int)*arg;
	int r = ioctl(s, (unsigned long)cmd, &v);
	*arg = (unsigned long)v;
	return r;
#endif
}

/* Winsock error codes map onto errno values. */
#define WSAEINTR            EINTR
#define WSAEBADF            EBADF
#define WSAEACCES           EACCES
#define WSAEFAULT           EFAULT
#define WSAEINVAL           EINVAL
#define WSAEMFILE           EMFILE
#define WSAEWOULDBLOCK      EWOULDBLOCK
#define WSAEINPROGRESS      EINPROGRESS
#define WSAEALREADY         EALREADY
#define WSAENOTSOCK         ENOTSOCK
#define WSAEDESTADDRREQ     EDESTADDRREQ
#define WSAEMSGSIZE         EMSGSIZE
#define WSAEPROTOTYPE       EPROTOTYPE
#define WSAENOPROTOOPT      ENOPROTOOPT
#define WSAEPROTONOSUPPORT  EPROTONOSUPPORT
#define WSAESOCKTNOSUPPORT  ESOCKTNOSUPPORT
#define WSAEOPNOTSUPP       EOPNOTSUPP
#define WSAEPFNOSUPPORT     EPFNOSUPPORT
#define WSAEAFNOSUPPORT     EAFNOSUPPORT
#define WSAEADDRINUSE       EADDRINUSE
#define WSAEADDRNOTAVAIL    EADDRNOTAVAIL
#define WSAENETDOWN         ENETDOWN
#define WSAENETUNREACH      ENETUNREACH
#define WSAENETRESET        ENETRESET
#define WSAECONNABORTED     ECONNABORTED
#define WSAECONNRESET       ECONNRESET
#define WSAENOBUFS          ENOBUFS
#define WSAEISCONN          EISCONN
#define WSAENOTCONN         ENOTCONN
#define WSAESHUTDOWN        ESHUTDOWN
#define WSAETOOMANYREFS     ETOOMANYREFS
#define WSAETIMEDOUT        ETIMEDOUT
#define WSAECONNREFUSED     ECONNREFUSED
#define WSAELOOP            ELOOP
#define WSAENAMETOOLONG     ENAMETOOLONG
#define WSAEHOSTDOWN        EHOSTDOWN
#define WSAEHOSTUNREACH     EHOSTUNREACH
#define WSAENOTEMPTY        ENOTEMPTY
#define WSAEUSERS           EUSERS
#define WSAEDQUOT           EDQUOT
#define WSAESTALE           ESTALE
#define WSAEREMOTE          EREMOTE
#define WSAEPROCLIM         10067
#define WSAEDISCON          10101
#define WSASYSNOTREADY      10091
#define WSAVERNOTSUPPORTED  10092
#define WSANOTINITIALISED   10093

#ifdef __cplusplus
/* inet_ntoa taking the Windows-style IN_ADDR. */
static inline char *inet_ntoa(IN_ADDR a)
{
	struct in_addr x;
	x.s_addr = a.s_addr;
	return ::inet_ntoa(x);
}
#endif

#endif /* WWSOCKET_H */
