#define _CRT_SECURE_NO_WARNINGS
#define SDL_MAIN_HANDLED

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#include <io.h>
#include "platform/native_win32.h"
#else
#include <unistd.h>
#endif

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#define _EnterCriticalSection(x)
#define EnterCriticalSection(x)
#define ExitCriticalSection()

#include "platform/native_assets.h"
#include "platform/native_log.h"
#include "platform/native_memory.h"
#include "platform/native_perf.h"
#include "platform/native_replay_scheduler.h"
#include "platform/native_savestate.h"

#include <platform.h>

#include "game/game_unity.h"

#include "game/zGlobal_RDATA.c"
#include "game/zGlobal_DATA.c"
#include "game/zGlobal_SDATA.c"

#undef RECT

#include "platform/native_disc_image.c"
#include "platform/native_assets.c"
#include "platform/native_audio.c"
#include "platform/native_memory.c"
#include "platform/native_checkpoint.c"
#include "platform/native_checkpoint_file.c"
#include "platform/native_cd.c"
#include "platform/native_gpu_links.c"
#include "platform/native_gpu.c"
#include "platform/native_gte_core.c"
#include "platform/native_glad.c"
#include "platform/native_input.c"
#include "platform/native_inline_c.c"
#include "platform/native_libapi.c"
#include "platform/native_libetc.c"
#include "platform/gte_matrix.c"
#include "platform/native_libgte.c"
#include "platform/native_libgpu.c"
#include "platform/native_libpad.c"
#include "platform/native_libspu.c"
#include "platform/native_log.c"
#include "platform/native_memcard.c"
#include "platform/native_memcard_adapter.c"
#include "platform/native_perf.c"
#include "platform/native_platform.c"
#include "platform/native_replay_scheduler.c"
#include "platform/native_renderer.c"
#include "platform/native_savestate.c"
#include "platform/native_state.c"
#include "platform/native_str.c"

#ifndef CC
#if defined(__GNUC__)
#if _WIN32
#ifndef __clang__
#define CC "MINGW-GCC"
#else
#define CC "MINGW-CLANG"
#endif
#else
#ifndef __clang__
#define CC "GCC"
#else
#define CC "CLANG"
#endif
#endif
#elif defined(_MSC_VER)
#define CC "MSVC"
#else
#define CC "Unknown"
#endif
#endif

#ifndef CTR_NATIVE_VERSION
#define CTR_NATIVE_VERSION "0.0.0-dev"
#endif

#ifndef CTR_NATIVE_BUILD_ID
#define CTR_NATIVE_BUILD_ID "unknown"
#endif

static int NativeConsole_ShouldPauseOnError(void)
{
#if defined(_WIN32)
	DWORD consoleProcesses[2];
	DWORD consoleProcessCount;

	if (GetConsoleWindow() == NULL)
		return 0;

	consoleProcessCount = GetConsoleProcessList(consoleProcesses, (DWORD)(sizeof(consoleProcesses) / sizeof(consoleProcesses[0])));
	return (consoleProcessCount == 1) && (consoleProcesses[0] == GetCurrentProcessId());
#else
	return 0;
#endif
}

static s32 NativeConsole_Return(const u32 result)
{
	if ((result != 0) && NativeConsole_ShouldPauseOnError())
	{
		fflush(stdout);
		fflush(stderr);
		fprintf(stderr, "\n[CTR Native] Press Enter to close this window...");
		fflush(stderr);

		while (getchar() != '\n' && !feof(stdin))
		{
		}
	}

	return (s32)result;
}

// TODO(aalhendi): just make an argparser?
static int NativeArg_IsVersion(const char *arg)
{
	return (arg != NULL) && ((strcmp(arg, "--version") == 0) || (strcmp(arg, "-v") == 0));
}


#if defined(_WIN32)
static LONG WINAPI NativeCrashTrace(EXCEPTION_POINTERS *info)
{
	FILE *file = fopen("crash-trace.txt", "w");
	if (file != NULL)
	{
		const CONTEXT *context = info->ContextRecord;
		fprintf(file, "code %08lx address %p base %p\n", (unsigned long)info->ExceptionRecord->ExceptionCode,
		        info->ExceptionRecord->ExceptionAddress, (void *)GetModuleHandleA(NULL));
		fprintf(file, "eip %08lx esp %08lx ebp %08lx\n", (unsigned long)context->Eip, (unsigned long)context->Esp,
		        (unsigned long)context->Ebp);
		const DWORD *stack = (const DWORD *)context->Esp;
		for (int i = 0; i < 512; i++)
		{
			fprintf(file, "%08lx\n", (unsigned long)stack[i]);
		}
		fclose(file);
	}
	return EXCEPTION_CONTINUE_SEARCH;
}
#endif

int main(int argc, char *argv[])
{
#if defined(_WIN32)
	SetUnhandledExceptionFilter(NativeCrashTrace);
#endif
	bool rogueLaunch = false;
	uint32_t rogueSeed = 0;
	int rogueCharacter = CRASH_BANDICOOT;
	for (int argIndex = 1; argIndex < argc; argIndex++)
	{
		const char *arg = argv[argIndex];
		const char *seedValue = NULL;
		if (strncmp(arg, "--ctr-run=", sizeof("--ctr-run=") - 1) == 0)
			seedValue = arg + sizeof("--ctr-run=") - 1;
		else if (strncmp(arg, "--rogue-circuit=", sizeof("--rogue-circuit=") - 1) == 0)
			seedValue = arg + sizeof("--rogue-circuit=") - 1;
		if (strcmp(arg, "--ctr-run") == 0 || strcmp(arg, "--rogue-circuit") == 0)
		{
			rogueLaunch = true;
			rogueSeed = (uint32_t)SDL_GetPerformanceCounter();
		}
		else if (seedValue != NULL)
		{
			char *end;
			unsigned long long seed = strtoull(seedValue, &end, 10);
			if (*seedValue < '0' || *seedValue > '9' || *end != '\0' || seed > UINT32_MAX)
			{
				fprintf(stderr, "Use --ctr-run=SEED with a decimal seed from 0 to 4294967295.\n");
				return 1;
			}
			rogueLaunch = true;
			rogueSeed = (uint32_t)seed;
		}
		else if (strncmp(arg, "--ctr-run-race=", sizeof("--ctr-run-race=") - 1) == 0)
		{
			const char *value = arg + sizeof("--ctr-run-race=") - 1;
			char *end;
			unsigned long race = strtoul(value, &end, 10);
			if (*value < '1' || *value > '9' || *end != '\0' || race > 100000)
			{
				fprintf(stderr, "Use --ctr-run-race=N with a race number from 1 to 100000.\n");
				return 1;
			}
			RogueGame_SetLaunchRace((unsigned)race);
			if (!rogueLaunch)
			{
				rogueLaunch = true;
				rogueSeed = (uint32_t)SDL_GetPerformanceCounter();
			}
		}
		else if (strncmp(arg, "--ctr-run-event=", sizeof("--ctr-run-event=") - 1) == 0)
		{
			if (!RogueGame_ForceEvent(arg + sizeof("--ctr-run-event=") - 1))
			{
				fprintf(stderr, "Use --ctr-run-event=NAME with an event name such as lights-out or tnt-delivery.\n");
				return 1;
			}
		}
		else if (strncmp(arg, "--rogue-character=", sizeof("--rogue-character=") - 1) == 0)
		{
			const char *value = arg + sizeof("--rogue-character=") - 1;
			char *end;
			long id = strtol(value, &end, 10);
			if (*value < '0' || *value > '9' || *end != '\0' || id < CRASH_BANDICOOT || id > FAKE_CRASH)
			{
				fprintf(stderr, "Use --rogue-character=ID with a playable racer ID from 0 to 14.\n");
				return 1;
			}
			rogueCharacter = (int)id;
		}
		if (NativeArg_IsVersion(arg))
		{
			printf("CTR Native %s (%s)\n", CTR_NATIVE_VERSION, CTR_NATIVE_BUILD_ID);
			return 0;
		}
	}

	if (rogueLaunch)
	{
		RogueGame_QueueLaunch(rogueSeed, rogueCharacter);
	}

	printf("[CTR Native] Starting...\n");
	fflush(stdout);

	const char *sdlBasePath = SDL_GetBasePath();
	printf("[CTR Native] SDL base path: %s\n", sdlBasePath ? sdlBasePath : "(null)");
	fflush(stdout);

	if (!NativeAssets_Init(sdlBasePath))
	{
		fprintf(stderr, "[CTR Native] Failed to initialize asset paths.\n");
		return NativeConsole_Return(1);
	}

	printf("[CTR Native] Version: %s (%s)\n", CTR_NATIVE_VERSION, CTR_NATIVE_BUILD_ID);
	printf("[CTR Native] Built with: " CC "\n");
	printf("[CTR Native] Base: %s\n", NativeAssets_GetBaseDir());
	printf("[CTR Native] Assets: %s\n", NativeAssets_GetAssetDir());
	fflush(stdout);

	if (chdir(NativeAssets_GetBaseDir()) != 0)
	{
		fprintf(stderr, "[CTR Native] Failed to enter base directory: %s\n", NativeAssets_GetBaseDir());
		return NativeConsole_Return(1);
	}

	if (!NativeAssets_Validate())
	{
		return NativeConsole_Return(1);
	}

#if defined(CTR_INTERNAL)
	if (NativeReplayScheduler_PrepareReportFromArgs(argc, argv) != 0)
	{
		return NativeConsole_Return(1);
	}
#endif

#ifdef USE_16BY9
	printf("[CTR Native] Widescreen\n");
	Platform_Init("Crash Team Racing", 1280, 720);
#else
	printf("[CTR Native] 4:3\n");
	Platform_Init("Crash Team Racing", 800, 600);
#endif

#if defined(CTR_INTERNAL)
	if (NativePerf_ConfigureFromArgs(argc, argv) != 0)
	{
		Platform_LogFlush();
		Platform_Shutdown();
		return NativeConsole_Return(1);
	}
#endif

	Platform_InitScratchpad();
	Platform_RepairResidentPointers(0);

#if defined(CTR_INTERNAL)
	if (NativeReplayScheduler_ConfigureFromArgs(argc, argv) != 0)
	{
		Platform_LogFlush();
		Platform_Shutdown();
		return NativeConsole_Return(1);
	}
#else
	(void)argc;
	(void)argv;
#endif

	const int result = CTR_Main();

	Platform_Shutdown();
	return NativeConsole_Return(result);
}
