#ifndef FFX_HOST_H
#define FFX_HOST_H

/* What the platform layer needs from the operating system. One implementation per system: host_posix.c, host_windows.c.
 * Everything else in this directory is standard C. */

/* Coroutines: stacks that hand over to each other. Exactly one of them runs at any time. */
typedef struct HostCoro HostCoro;
HostCoro *hostCoroSelf(void);                      /* the running one; the first call names the caller's stack */
HostCoro *hostCoroCreate(void (*body)(void *), void *arg);
void hostCoroSwitch(HostCoro *to);                 /* returns when somebody switches back */
void hostCoroFinish(HostCoro *to);                 /* ends the running coroutine, does not return */
void hostCoroDestroy(HostCoro *coro);              /* throws a suspended coroutine away */

#ifdef _WIN32
int hostOnStack(const void *pointer);            /* a native callback argument in the current stack */
#endif

/* Calls fn about once per second on a thread of its own. */
void hostStartWatchdog(void (*fn)(void));

/* On a crash: calls fn (which must do no more than a crashed program can), prints the call stack, ends the program. */
void hostCatchCrashes(void (*fn)(void));

int hostIsDirectory(const char *path);
int hostMakeDirectory(const char *path);           /* 0 if it exists afterwards */
int hostRemove(const char *path);                  /* a file or an empty directory; 0 on success */
/* Calls entry for each name in the directory, without "." and "..", in ascending order. Returns -1 if it cannot be read. */
int hostListDirectory(const char *path, void (*entry)(void *context, const char *name), void *context);

#endif
