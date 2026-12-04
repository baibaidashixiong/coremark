/*
Copyright 2018 Embedded Microprocessor Benchmark Consortium (EEMBC)

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/

#include <stdio.h>
#include <stdlib.h>
#include <windows.h>

#include "coremark.h"

#if (MEM_METHOD == MEM_MALLOC)
void *
portable_malloc(ee_size_t size)
{
    return malloc(size);
}

void
portable_free(void *p)
{
    free(p);
}
#else
void *
portable_malloc(ee_size_t size)
{
    (void)size;
    return NULL;
}

void
portable_free(void *p)
{
    (void)p;
}
#endif

#if (SEED_METHOD == SEED_VOLATILE)
#if VALIDATION_RUN
volatile ee_s32 seed1_volatile = 0x3415;
volatile ee_s32 seed2_volatile = 0x3415;
volatile ee_s32 seed3_volatile = 0x66;
#endif
#if PERFORMANCE_RUN
volatile ee_s32 seed1_volatile = 0x0;
volatile ee_s32 seed2_volatile = 0x0;
volatile ee_s32 seed3_volatile = 0x66;
#endif
#if PROFILE_RUN
volatile ee_s32 seed1_volatile = 0x8;
volatile ee_s32 seed2_volatile = 0x8;
volatile ee_s32 seed3_volatile = 0x8;
#endif
volatile ee_s32 seed4_volatile = ITERATIONS;
volatile ee_s32 seed5_volatile = 0;
#endif /* SEED_METHOD == SEED_VOLATILE */

#define EE_TICKS_PER_SEC 1000000U

static LARGE_INTEGER timer_frequency;
static LARGE_INTEGER start_time_val;
static LARGE_INTEGER stop_time_val;
static DWORD         start_time_ms;
static DWORD         stop_time_ms;
static int           qpc_available;

void
start_time(void)
{
    if (qpc_available)
    {
        QueryPerformanceCounter(&start_time_val);
    }
    else
    {
        start_time_ms = GetTickCount();
    }
}

void
stop_time(void)
{
    if (qpc_available)
    {
        QueryPerformanceCounter(&stop_time_val);
    }
    else
    {
        stop_time_ms = GetTickCount();
    }
}

CORE_TICKS
get_time(void)
{
    if (qpc_available)
    {
        LONGLONG elapsed = stop_time_val.QuadPart - start_time_val.QuadPart;
        if (elapsed <= 0)
        {
            return 0;
        }
        return (CORE_TICKS)((elapsed * (LONGLONG)EE_TICKS_PER_SEC)
                            / timer_frequency.QuadPart);
    }

    return (CORE_TICKS)((DWORD)(stop_time_ms - start_time_ms) * 1000U);
}

secs_ret
time_in_secs(CORE_TICKS ticks)
{
    return ((secs_ret)ticks) / (secs_ret)EE_TICKS_PER_SEC;
}

ee_u32 default_num_contexts = MULTITHREAD;

void
portable_init(core_portable *p, int *argc, char *argv[])
{
#if PRINT_ARGS
    {
        int i;
        for (i = 0; i < *argc; i++)
        {
            ee_printf("Arg[%d]=%s\n", i, argv[i]);
        }
    }
#endif

    qpc_available = QueryPerformanceFrequency(&timer_frequency) != 0;
    if (!qpc_available)
    {
        ee_printf(
            "WARNING! QueryPerformanceCounter unavailable; using "
            "milliseconds.\n");
    }

    if (sizeof(ee_ptr_int) != sizeof(ee_u8 *))
    {
        ee_printf(
            "ERROR! Please define ee_ptr_int to a type that holds a "
            "pointer!\n");
    }
    if (sizeof(ee_u32) != 4)
    {
        ee_printf("ERROR! Please define ee_u32 to a 32b unsigned type!\n");
    }
#if (MAIN_HAS_NOARGC && (SEED_METHOD == SEED_ARG))
    ee_printf(
        "ERROR! Main has no argc, but SEED_METHOD defined to SEED_ARG!\n");
#endif

#if (MULTITHREAD > 1) && (SEED_METHOD == SEED_ARG)
    {
        int nargs = *argc;
        int i;
        if ((nargs > 1) && (argv[1][0] == 'M'))
        {
            default_num_contexts = parseval(argv[1] + 1);
            if (default_num_contexts == 0
                || default_num_contexts > MULTITHREAD)
            {
                default_num_contexts = MULTITHREAD;
            }
            --nargs;
            for (i = 1; i < nargs; i++)
            {
                argv[i] = argv[i + 1];
            }
            *argc = nargs;
        }
    }
#else
    (void)argc;
    (void)argv;
#endif

    p->portable_id = 1;
}

void
portable_fini(core_portable *p)
{
    p->portable_id = 0;
}

#if (MULTITHREAD > 1)
static DWORD WINAPI
core_thread(void *pres)
{
    iterate(pres);
    return 0;
}

ee_u8
core_start_parallel(core_results *res)
{
    res->port.thread
        = CreateThread(NULL, 0, core_thread, (LPVOID)res, 0, NULL);
    return (res->port.thread != NULL) ? 1 : 0;
}

ee_u8
core_stop_parallel(core_results *res)
{
    DWORD result;

    if (res->port.thread == NULL)
    {
        return 0;
    }
    result = WaitForSingleObject(res->port.thread, INFINITE);
    CloseHandle(res->port.thread);
    res->port.thread = NULL;
    return (result == WAIT_OBJECT_0) ? 1 : 0;
}
#endif /* MULTITHREAD > 1 */
