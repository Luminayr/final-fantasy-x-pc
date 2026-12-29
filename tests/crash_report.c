/* Integration test for port/platform/crash_report.c.
 * Spawns itself with FFX_TEST_CRASH=segv and FFX_TEST_CRASH=abort into a temporary directory and verifies
 * that the crash report file, context, watched values, backtrace, in-memory log ring, and .last marker work. */
#include "crash_report.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

static volatile unsigned int s_TestFrame = 4242;
static volatile int s_TestMap = 132;

static int fileContains(const char *path, const char *needle)
{
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0) {
        fclose(f);
        return 0;
    }
    char *buf = malloc((size_t)n + 1);
    if (!buf) {
        fclose(f);
        return 0;
    }
    size_t got = fread(buf, 1, (size_t)n, f);
    buf[got] = 0;
    fclose(f);
    int found = strstr(buf, needle) != NULL;
    free(buf);
    return found;
}

#ifndef _WIN32
static int runChildCase(const char *exe, const char *dir, const char *mode, const char *expectedSignal)
{
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        setenv("FFX_TEST_CRASH", mode, 1);
        setenv("FFX_TEST_CRASH_CHILD_DIR", dir, 1);
        execl(exe, exe, (char *)NULL);
        _exit(127);
    }
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) {
        perror("waitpid");
        return 1;
    }
    if (!WIFSIGNALED(status)) {
        fprintf(stderr, "FAIL (%s): child did not die by signal (status=%d)\n", mode, status);
        return 1;
    }
    char prev[4096] = { 0 };
    if (!ffxCrashTakePreviousReport(dir, prev, sizeof(prev))) {
        fprintf(stderr, "FAIL (%s): ffxCrashTakePreviousReport returned 0\n", mode);
        return 1;
    }
    if (ffxCrashTakePreviousReport(dir, prev, sizeof(prev))) {
        fprintf(stderr, "FAIL (%s): .last marker was not consumed\n", mode);
        return 1;
    }
    const char *mustHave[] = {
        "Final Fantasy X PC port crash report",
        "Version: test-0.1",
        expectedSignal,
        "Context:",
        "Region: PAL-test",
        "Game state:",
        "frame: 4242",
        "map_id: 132",
        "Backtrace (",
        "Last log output:",
        "hello from ffx crash ring",
    };
    for (size_t i = 0; i < sizeof(mustHave) / sizeof(mustHave[0]); i++) {
        if (!fileContains(prev, mustHave[i])) {
            fprintf(stderr, "FAIL (%s): report %s missing '%s'\n", mode, prev, mustHave[i]);
            return 1;
        }
    }
    remove(prev);
    return 0;
}
#endif

int main(int argc, char **argv)
{
    (void)argc;
    const char *childDir = getenv("FFX_TEST_CRASH_CHILD_DIR");
    if (childDir && *childDir) {
        ffxCrashInstall("test-0.1");
        ffxCrashSetOutput(childDir, "testsession");
        ffxCrashSetContext("Region", "PAL-test");
        ffxCrashWatch("frame", (const void *)&s_TestFrame, (int)sizeof(s_TestFrame), FFX_CRASH_WATCH_UNSIGNED);
        ffxCrashWatch("map_id", (const void *)&s_TestMap, (int)sizeof(s_TestMap), FFX_CRASH_WATCH_SIGNED);
        ffxCrashLogAppend("[ffx 10] hello from ffx crash ring\n", 35);
        ffxCrashTestTrigger();
        return 0;
    }
#ifdef _WIN32
    ffxCrashInstall("test-0.1");
    return 0;
#else
    char dir[] = "/tmp/ffx_crash_test_XXXXXX";
    if (!mkdtemp(dir)) {
        perror("mkdtemp");
        return 1;
    }
    int fail = 0;
    fail |= runChildCase(argv[0], dir, "segv", "SIGSEGV");
    fail |= runChildCase(argv[0], dir, "abort", "SIGABRT");
    rmdir(dir);
    if (!fail) {
        puts("crash_report: OK");
    }
    return fail;
#endif
}
