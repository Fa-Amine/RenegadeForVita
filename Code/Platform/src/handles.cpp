/*
** Win32 kernel handles (files, events, mutexes, threads) on pthreads.
**
** Windows code closes every kind of handle with CloseHandle and waits on
** events, mutexes and threads with the same WaitForSingleObject call, so each
** HANDLE here points at a tagged object that says what it holds.
*/
#include "wwplatform.h"

#include <errno.h>
#include <pthread.h>
#include <sys/time.h>
#include <time.h>

enum { WW_HANDLE_FILE = 0x46494C45, WW_HANDLE_EVENT, WW_HANDLE_MUTEX, WW_HANDLE_THREAD };

struct ww_handle {
	int kind;
	FILE *file;
	pthread_mutex_t lock;
	pthread_cond_t cond;
	bool manual_reset;
	bool signalled;        /* events; threads: finished */
	pthread_t owner;       /* mutexes */
	int depth;             /* mutexes: recursion count */
	void (*start)(void *); /* threads */
	void *arg;
};

static ww_handle *ww_new_handle(int kind)
{
	ww_handle *h = new ww_handle();
	h->kind = kind;
	pthread_mutex_init(&h->lock, NULL);
	pthread_cond_init(&h->cond, NULL);
	return h;
}

static ww_handle *ww_get(HANDLE handle, int kind)
{
	if (!handle || handle == INVALID_HANDLE_VALUE) return NULL;
	ww_handle *h = (ww_handle *)handle;
	return h->kind == kind ? h : NULL;
}

/* Absolute deadline for pthread timed waits. */
static void ww_deadline(DWORD ms, struct timespec *ts)
{
	struct timeval now;
	gettimeofday(&now, NULL);
	long long ns = (long long)now.tv_usec * 1000 + (long long)(ms % 1000) * 1000000;
	ts->tv_sec = now.tv_sec + ms / 1000 + (time_t)(ns / 1000000000);
	ts->tv_nsec = (long)(ns % 1000000000);
}

HANDLE ww_handle_from_file(FILE *f)
{
	if (!f) return INVALID_HANDLE_VALUE;
	ww_handle *h = ww_new_handle(WW_HANDLE_FILE);
	h->file = f;
	return (HANDLE)h;
}

FILE *ww_handle_file(HANDLE handle)
{
	ww_handle *h = ww_get(handle, WW_HANDLE_FILE);
	return h ? h->file : NULL;
}

extern "C" {

BOOL CloseHandle(HANDLE handle)
{
	if (!handle || handle == INVALID_HANDLE_VALUE) return FALSE;
	ww_handle *h = (ww_handle *)handle;
	BOOL ok = TRUE;
	switch (h->kind) {
	case WW_HANDLE_FILE:
		ok = fclose(h->file) == 0;
		break;
	case WW_HANDLE_THREAD:
		/* The thread may still be running: it frees nothing of ours, but it
		** reads h when it finishes, so a running thread's handle is leaked. */
		pthread_mutex_lock(&h->lock);
		if (!h->signalled) { h->kind = 0; pthread_mutex_unlock(&h->lock); return TRUE; }
		pthread_mutex_unlock(&h->lock);
		break;
	case WW_HANDLE_EVENT:
	case WW_HANDLE_MUTEX:
		break;
	default:
		return FALSE;
	}
	pthread_cond_destroy(&h->cond);
	pthread_mutex_destroy(&h->lock);
	delete h;
	return ok;
}

HANDLE CreateEvent(void *security, BOOL manual_reset, BOOL initial_state, const char *name)
{
	(void)security; (void)name;
	ww_handle *h = ww_new_handle(WW_HANDLE_EVENT);
	h->manual_reset = manual_reset != FALSE;
	h->signalled = initial_state != FALSE;
	return (HANDLE)h;
}

BOOL SetEvent(HANDLE event)
{
	ww_handle *h = ww_get(event, WW_HANDLE_EVENT);
	if (!h) return FALSE;
	pthread_mutex_lock(&h->lock);
	h->signalled = true;
	pthread_cond_broadcast(&h->cond);
	pthread_mutex_unlock(&h->lock);
	return TRUE;
}

BOOL ResetEvent(HANDLE event)
{
	ww_handle *h = ww_get(event, WW_HANDLE_EVENT);
	if (!h) return FALSE;
	pthread_mutex_lock(&h->lock);
	h->signalled = false;
	pthread_mutex_unlock(&h->lock);
	return TRUE;
}

HANDLE CreateMutex(void *security, BOOL initial_owner, const char *name)
{
	(void)security; (void)name;
	ww_handle *h = ww_new_handle(WW_HANDLE_MUTEX);
	if (initial_owner) { h->owner = pthread_self(); h->depth = 1; }
	return (HANDLE)h;
}

BOOL ReleaseMutex(HANDLE mutex)
{
	ww_handle *h = ww_get(mutex, WW_HANDLE_MUTEX);
	if (!h) return FALSE;
	pthread_mutex_lock(&h->lock);
	BOOL ok = FALSE;
	if (h->depth > 0 && pthread_equal(h->owner, pthread_self())) {
		if (--h->depth == 0) pthread_cond_broadcast(&h->cond);
		ok = TRUE;
	}
	pthread_mutex_unlock(&h->lock);
	return ok;
}

/* True when a wait on h can finish now; takes the event or mutex if so. */
static bool ww_try_acquire(ww_handle *h)
{
	switch (h->kind) {
	case WW_HANDLE_EVENT:
		if (!h->signalled) return false;
		if (!h->manual_reset) h->signalled = false;
		return true;
	case WW_HANDLE_MUTEX:
		if (h->depth > 0 && !pthread_equal(h->owner, pthread_self())) return false;
		h->owner = pthread_self();
		h->depth++;
		return true;
	case WW_HANDLE_THREAD:
		return h->signalled;
	}
	return false;
}

DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds)
{
	if (!handle || handle == INVALID_HANDLE_VALUE) return WAIT_FAILED;
	ww_handle *h = (ww_handle *)handle;
	if (h->kind != WW_HANDLE_EVENT && h->kind != WW_HANDLE_MUTEX && h->kind != WW_HANDLE_THREAD)
		return WAIT_FAILED;

	struct timespec deadline;
	if (milliseconds != INFINITE) ww_deadline(milliseconds, &deadline);

	DWORD result = WAIT_OBJECT_0;
	pthread_mutex_lock(&h->lock);
	while (!ww_try_acquire(h)) {
		if (milliseconds == INFINITE) {
			pthread_cond_wait(&h->cond, &h->lock);
		} else if (milliseconds == 0 ||
		           pthread_cond_timedwait(&h->cond, &h->lock, &deadline) == ETIMEDOUT) {
			result = ww_try_acquire(h) ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
			break;
		}
	}
	pthread_mutex_unlock(&h->lock);
	return result;
}

static void *ww_thread_main(void *param)
{
	ww_handle *h = (ww_handle *)param;
	h->start(h->arg);
	pthread_mutex_lock(&h->lock);
	bool orphaned = h->kind == 0; /* CloseHandle ran while we were busy */
	h->signalled = true;
	pthread_cond_broadcast(&h->cond);
	pthread_mutex_unlock(&h->lock);
	if (orphaned) {
		pthread_cond_destroy(&h->cond);
		pthread_mutex_destroy(&h->lock);
		delete h;
	}
	return NULL;
}

uintptr_t _beginthread(void (*start)(void *), unsigned stack_size, void *arg)
{
	ww_handle *h = ww_new_handle(WW_HANDLE_THREAD);
	h->start = start;
	h->arg = arg;
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	if (stack_size) pthread_attr_setstacksize(&attr, stack_size < 65536 ? 65536 : stack_size);
	pthread_t tid;
	int rc = pthread_create(&tid, &attr, ww_thread_main, h);
	pthread_attr_destroy(&attr);
	if (rc != 0) {
		pthread_cond_destroy(&h->cond);
		pthread_mutex_destroy(&h->lock);
		delete h;
		return (uintptr_t)-1;
	}
	return (uintptr_t)h;
}

/* _beginthreadex runs a function that returns an exit code. The code is
** dropped: nothing in the game reads it back with GetExitCodeThread. */
struct ww_thread_ex_args {
	unsigned (__stdcall *start)(void *);
	void *arg;
};

static void ww_thread_ex_trampoline(void *param)
{
	ww_thread_ex_args args = *(ww_thread_ex_args *)param;
	delete (ww_thread_ex_args *)param;
	args.start(args.arg);
}

uintptr_t _beginthreadex(void *, unsigned stack_size, unsigned (__stdcall *start)(void *), void *arg, unsigned, unsigned *thread_id)
{
	ww_thread_ex_args *args = new ww_thread_ex_args;
	args->start = start;
	args->arg = arg;
	uintptr_t h = _beginthread(ww_thread_ex_trampoline, stack_size, args);
	if (h == (uintptr_t)-1) {
		delete args;
		return 0; /* _beginthreadex reports failure as 0 */
	}
	if (thread_id) *thread_id = (unsigned)h;
	return h;
}

}
