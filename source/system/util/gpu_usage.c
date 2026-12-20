//Includes.
#include "system/util/gpu_usage.h"

#if DEF_GPU_USAGE_API_ENABLE
#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#include "3ds.h"
#include "citro3d.h"

#include "system/draw/draw.h"
#include "system/util/err_types.h"
#include "system/util/log.h"
#include "system/util/sync.h"
#include "system/util/thread_types.h"
#include "system/util/util.h"

//Defines.
#define STACK_SIZE				(uint32_t)(2048)	//Stack size for worker threads.

#define GPU_USAGE_X				(float)(300)		//X offset for GPU usage info in px.
#define GPU_USAGE_Y				(float)(77.5)		//Y offset for GPU usage info in px.
#define GPU_USAGE_WIDTH			(float)(100)		//Element width for GPU usage info in px.
#define GPU_USAGE_HEIGHT		(float)(10)			//Element height for GPU usage info in px.

#define FONT_SIZE_GPU_USAGE		(float)(11.00)		//Font size for GPU usage info in px.

//Typedefs.
//N/A.

//Prototypes.
void Util_gpu_usage_calculate_thread(void* arg);

//Variables.
static bool util_gpu_usage_init = false;
static bool util_gpu_usage_show_flag = false;
static float util_gpu_usage = NAN;
static Sync_data util_gpu_usage_mutex = { 0, };
static Thread util_gpu_usage_thread_handle = 0;
static Handle util_gpu_usage_timer_handle = 0;

//Code.
uint32_t Util_gpu_usage_init(void)
{
	uint32_t result = DEF_ERR_OTHER;

	if(util_gpu_usage_init)
		goto already_inited;

	util_gpu_usage_show_flag = false;

	result = Util_sync_create(&util_gpu_usage_mutex, SYNC_TYPE_NON_RECURSIVE_MUTEX);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_sync_create, false, result);
		goto error_other;
	}

	result = GSPGPU_SetPerfLogMode(true);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(GSPGPU_SetPerfLogMode, false, result);
		goto error_other;
	}

	util_gpu_usage_init = true;
	util_gpu_usage_thread_handle = threadCreate(Util_gpu_usage_calculate_thread, NULL, STACK_SIZE, DEF_THREAD_SYSTEM_PRIORITY_REALTIME, 0, false);
	if(!util_gpu_usage_thread_handle)
	{
		DEF_LOG_RESULT(threadCreate, false, DEF_ERR_OTHER);
		goto nintendo_api_failed;
	}

	return DEF_SUCCESS;

	already_inited:
	return DEF_ERR_ALREADY_INITIALIZED;

	nintendo_api_failed:
	Util_sync_destroy(&util_gpu_usage_mutex);
	util_gpu_usage_init = false;
	return DEF_ERR_OTHER;

	error_other:
	Util_sync_destroy(&util_gpu_usage_mutex);
	return result;
}

void Util_gpu_usage_exit(void)
{
	if(!util_gpu_usage_init)
		return;

	util_gpu_usage_init = false;
	svcSignalEvent(util_gpu_usage_timer_handle);
	if(util_gpu_usage_thread_handle)
	{
		threadJoin(util_gpu_usage_thread_handle, DEF_THREAD_WAIT_TIME);
		threadFree(util_gpu_usage_thread_handle);
	}
	Util_sync_destroy(&util_gpu_usage_mutex);

	GSPGPU_SetPerfLogMode(false);
}

float Util_gpu_usage_get_gpu_usage(void)
{
	float usage = 0;

	if(!util_gpu_usage_init)
		return NAN;

	Util_sync_lock(&util_gpu_usage_mutex, UINT64_MAX);
	usage = util_gpu_usage;
	Util_sync_unlock(&util_gpu_usage_mutex);

	return usage;
}

bool Util_gpu_usage_query_show_flag(void)
{
	if(!util_gpu_usage_init)
		return false;

	return util_gpu_usage_show_flag;
}

void Util_gpu_usage_set_show_flag(bool flag)
{
	if(!util_gpu_usage_init)
		return;

	util_gpu_usage_show_flag = flag;
}

void Util_gpu_usage_draw(void)
{
	char msg_cache[32] = { 0, };
	Draw_image_data background = Draw_get_empty_image();

	if(!util_gpu_usage_init)
		return;

	//%f expects double.
	snprintf(msg_cache, sizeof(msg_cache), "GPU: %.1f%%", (double)Util_gpu_usage_get_gpu_usage());

	Draw_with_scale_c(msg_cache, GPU_USAGE_X, GPU_USAGE_Y, FONT_SIZE_GPU_USAGE, DEF_DRAW_NORMAL_SCALE_AND_COMPACT, DEF_DRAW_BLACK,
	DRAW_X_ALIGN_RIGHT, DRAW_Y_ALIGN_TOP, GPU_USAGE_WIDTH, GPU_USAGE_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_WHITE);
}

void Util_gpu_usage_calculate_thread(void* arg)
{
	(void)arg;
	GSPGPU_PerfLog log_old = { 0, };
	GSPGPU_PerfLog log = { 0, };
	DEF_LOG_STRING("Thread started.");

	svcCreateTimer(&util_gpu_usage_timer_handle, RESET_PULSE);
	svcSetTimer(util_gpu_usage_timer_handle, 0, DEF_UTIL_MS_TO_NS(1000));

	while(util_gpu_usage_init)
	{
		uint32_t result = DEF_ERR_OTHER;

		//Update GPU usage every 1000ms.
		svcWaitSynchronization(util_gpu_usage_timer_handle, U64_MAX);

		memcpy(&log_old, &log, sizeof(GSPGPU_PerfLog));
		result = GSPGPU_GetPerfLog(&log);

		Util_sync_lock(&util_gpu_usage_mutex, UINT64_MAX);
		if(result == DEF_SUCCESS)
		{
			double time_us = (Util_get_diff(log.entries[GSPGPU_EVENT_PSC0].totalDurationUs, log_old.entries[GSPGPU_EVENT_PSC0].totalDurationUs, UINT32_MAX));

			time_us += (Util_get_diff(log.entries[GSPGPU_EVENT_PSC1].totalDurationUs, log_old.entries[GSPGPU_EVENT_PSC1].totalDurationUs, UINT32_MAX));
			time_us += (Util_get_diff(log.entries[GSPGPU_EVENT_PPF].totalDurationUs, log_old.entries[GSPGPU_EVENT_PPF].totalDurationUs, UINT32_MAX));
			time_us += (Util_get_diff(log.entries[GSPGPU_EVENT_P3D].totalDurationUs, log_old.entries[GSPGPU_EVENT_P3D].totalDurationUs, UINT32_MAX));

			util_gpu_usage = Util_min_d((time_us / 10000.0), 100);
		}
		else
			util_gpu_usage = NAN;

		Util_sync_unlock(&util_gpu_usage_mutex);
	}

	svcCancelTimer(util_gpu_usage_timer_handle);
	svcCloseHandle(util_gpu_usage_timer_handle);

	DEF_LOG_STRING("Thread exit.");
	threadExit(0);
}
#endif //DEF_GPU_USAGE_API_ENABLE
