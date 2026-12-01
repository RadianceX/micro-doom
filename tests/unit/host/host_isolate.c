/*
 * Copyright (C) 2026 RadianceX
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file
 * @brief Run a Unity test in a forked child; see host_isolate.h.
 */

#include "host_isolate.h"

#include <execinfo.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <stdint.h>

#include "unity_internals.h"

/** @brief Print a backtrace for a crash in the child, so a failing scenario says where it died. */
static void crash_handler(int signal_number)
{
    void *frames[32];
    const int count = backtrace(frames, 32);
    (void)dprintf(STDERR_FILENO, "child crashed with signal %d, backtrace:\n", signal_number);
    backtrace_symbols_fd(frames, count, STDERR_FILENO);
    _exit(128 + signal_number);
}

/** @brief Install crash_handler() on an alternate stack (the engine runs on its own stack). */
static void install_crash_handler(void)
{
    static uint8_t alternate_stack[64u * 1024u];
    stack_t stack = {.ss_sp = alternate_stack, .ss_size = sizeof(alternate_stack), .ss_flags = 0};
    (void)sigaltstack(&stack, NULL);
    struct sigaction action = {.sa_handler = crash_handler, .sa_flags = SA_ONSTACK};
    (void)sigemptyset(&action.sa_mask);
    (void)sigaction(SIGSEGV, &action, NULL);
    (void)sigaction(SIGBUS, &action, NULL);
    (void)sigaction(SIGFPE, &action, NULL);
    (void)sigaction(SIGABRT, &action, NULL);
}

void host_run_isolated(void (*fn)(void), const char *name, int line)
{
    const char *filter = getenv("HOST_TEST_FILTER");
    if ((filter != NULL) && (strstr(name, filter) == NULL))
    {
        return;
    }
    (void)fflush(stdout);
    const pid_t pid = fork();
    if (pid == 0)
    {
        install_crash_handler();
        const UNITY_COUNTER_TYPE failures_before = Unity.TestFailures;
        UnityDefaultTestRun(fn, name, line);
        (void)fflush(stdout);
        exit(Unity.TestFailures > failures_before ? 1 : 0);
    }
    int status = 0;
    (void)waitpid(pid, &status, 0);
    ++Unity.NumberOfTests;
    if (!(WIFEXITED(status) && (WEXITSTATUS(status) == 0)))
    {
        ++Unity.TestFailures;
        if (!WIFEXITED(status))
        {
            (void)printf("%s:%d:%s:FAIL: child process died (status 0x%x)\n", Unity.TestFile, line,
                         name, (unsigned)status);
        }
    }
}

size_t host_in_child(void (*fn)(void), char *buffer, size_t capacity)
{
    int fds[2];
    size_t used = 0u;

    if ((capacity == 0u) || (pipe(fds) != 0))
    {
        return 0u;
    }
    (void)fflush(stdout);
    const pid_t pid = fork();
    if (pid == 0)
    {
        (void)close(fds[0]);
        (void)dup2(fds[1], STDOUT_FILENO);
        (void)close(fds[1]);
        fn();
        (void)fflush(stdout);
        exit(0);
    }
    (void)close(fds[1]);
    for (;;)
    {
        const ssize_t got = read(fds[0], &buffer[used], capacity - 1u - used);
        if (got <= 0)
        {
            break;
        }
        used += (size_t)got;
        if (used >= (capacity - 1u))
        {
            break;
        }
    }
    (void)close(fds[0]);
    int status = 0;
    (void)waitpid(pid, &status, 0);
    buffer[used] = '\0';
    return used;
}
