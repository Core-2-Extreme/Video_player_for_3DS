//Includes.
#include "system/util/net_usage.h"

#if DEF_NET_USAGE_API_ENABLE
#include <inttypes.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>

#include "3ds.h"

#include "system/draw/draw.h"
#include "system/util/err_types.h"
#include "system/util/log.h"
#include "system/util/str.h"
#include "system/util/sync.h"
#include "system/util/thread_types.h"
#include "system/util/util.h"

//Defines.
#define STACK_SIZE				(uint32_t)(2048)	//Stack size for worker threads.

#define NET_USAGE_X				(float)(300)		//X offset for NET usage info in px.
#define NET_USAGE_Y				(float)(90)			//Y offset for NET usage info in px.
#define NET_USAGE_WIDTH			(float)(100)		//Element width for NET usage info in px.
#define NET_USAGE_HEIGHT		(float)(30)			//Element height for NET usage info in px.

#define FONT_SIZE_NET_USAGE		(float)(11.00)		//Font size for NET usage info in px.

//Typedefs.
//N/A.

//Prototypes.
void Util_net_usage_calculate_thread(void* arg);

//Variables.
static bool util_net_usage_init = false;
static bool util_net_usage_show_flag = false;
static uint32_t util_net_usage_download_speed = 0;
static uint32_t util_net_usage_upload_speed = 0;
static Sync_data util_net_usage_mutex = { 0, };
static Thread util_net_usage_thread_handle = 0;
static Handle util_net_usage_timer_handle = 0;

//Code.




//todo replace with libctru API after https://github.com/devkitPro/libctru/pull/613 got merged.
#include <errno.h>
#define SYNC_ERROR ENODEV
#define NETOPT_STACK_STATISTICS 0x1006

typedef struct
{
	u64 r_total_size;          ///< Total received data size in bytes (unicast + broadcast + multicast).
	u32 r_success_non_unicast; ///< Number of broadcast or multicast packets received.
	u32 r_success_unicast;     ///< Number of unicast packets received.
	u32 r_disallowed;          ///< Number of packets dropped because stack was disallowed to RX.
	u32 unused_0x14;
	u32 r_unknown_buffer_id;   ///< Number of packets dropped due to internal buffer ID mismatch.
	u32 s_success_unicast;     ///< Number of unicast packets sent.
	u64 s_total_size;          ///< Total sent data size in bytes (unicast + broadcast + multicast).
	u32 s_success_non_unicast; ///< Number of broadcast or multicast packets sent.
	u32 s_disallowed;          ///< Number of packets dropped because stack was disallowed to TX.
	u32 unused_0x30;
	u32 unused_0x34;
} SOCU_StackStatistics;

s32 _net_convert_error(s32 sock_retval);

static int SOCU_GetNetworkOpt_(Handle handle, int level, NetworkOpt optname, void * optval, socklen_t * optlen)
{
	int			  i, ret;
	u32			  *cmdbuf	  = getThreadCommandBuffer();
	u32			  *staticbufs = getThreadStaticBuffers();
	u32			  saved_threadstorage[2];

	cmdbuf[0] = IPC_MakeHeader(0x1A,3,0); //0x1A00C0
	cmdbuf[1] = level;
	cmdbuf[2] = optname;
	cmdbuf[3] = *optlen;

	// Save the thread storage values
	for(i = 0 ; i < 2 ; ++i)
		saved_threadstorage[i] = staticbufs[i];

	staticbufs[0] = IPC_Desc_StaticBuffer(*optlen, 0);
	staticbufs[1] = (u32)optval;

	ret = svcSendSyncRequest(handle);

	// Restore the thread storage values
	for(i = 0 ; i < 2 ; ++i)
		staticbufs[i] = saved_threadstorage[i];

	if(R_FAILED(ret)) {
		errno = SYNC_ERROR;
		return ret;
	}

	ret = (int)cmdbuf[1];
	if(R_FAILED(ret))
	{
		errno = SYNC_ERROR;
		return ret;

	}

	ret = _net_convert_error(cmdbuf[2]);

	if(ret < 0) {
		errno = -ret;
		return -1;
	}

	*optlen = cmdbuf[3];

	return ret;
}




uint32_t Util_net_usage_init(void)
{
	uint32_t result = DEF_ERR_OTHER;

	if(util_net_usage_init)
		goto already_inited;

	util_net_usage_show_flag = false;

	result = Util_sync_create(&util_net_usage_mutex, SYNC_TYPE_NON_RECURSIVE_MUTEX);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_sync_create, false, result);
		goto error_other;
	}

	util_net_usage_init = true;
	util_net_usage_thread_handle = threadCreate(Util_net_usage_calculate_thread, NULL, STACK_SIZE, DEF_THREAD_SYSTEM_PRIORITY_REALTIME, 0, false);
	if(!util_net_usage_thread_handle)
	{
		DEF_LOG_RESULT(threadCreate, false, DEF_ERR_OTHER);
		goto nintendo_api_failed;
	}

	return DEF_SUCCESS;

	already_inited:
	return DEF_ERR_ALREADY_INITIALIZED;

	nintendo_api_failed:
	Util_sync_destroy(&util_net_usage_mutex);
	util_net_usage_init = false;
	return DEF_ERR_OTHER;

	error_other:
	return result;
}

void Util_net_usage_exit(void)
{
	if(!util_net_usage_init)
		return;

	util_net_usage_init = false;
	svcSignalEvent(util_net_usage_timer_handle);
	if(util_net_usage_thread_handle)
	{
		threadJoin(util_net_usage_thread_handle, DEF_THREAD_WAIT_TIME);
		threadFree(util_net_usage_thread_handle);
	}
	Util_sync_destroy(&util_net_usage_mutex);
}

uint32_t Util_net_usage_get_net_download_speed(void)
{
	uint32_t speed = 0;

	if(!util_net_usage_init)
		return 0;

	Util_sync_lock(&util_net_usage_mutex, UINT64_MAX);
	speed = util_net_usage_download_speed;
	Util_sync_unlock(&util_net_usage_mutex);

	return speed;
}

uint32_t Util_net_usage_get_net_upload_speed(void)
{
	uint32_t speed = 0;

	if(!util_net_usage_init)
		return 0;

	Util_sync_lock(&util_net_usage_mutex, UINT64_MAX);
	speed = util_net_usage_upload_speed;
	Util_sync_unlock(&util_net_usage_mutex);

	return speed;
}

bool Util_net_usage_query_show_flag(void)
{
	if(!util_net_usage_init)
		return false;

	return util_net_usage_show_flag;
}

void Util_net_usage_set_show_flag(bool flag)
{
	if(!util_net_usage_init)
		return;

	util_net_usage_show_flag = flag;
}

void Util_net_usage_draw(void)
{
	uint32_t char_length = 0;
	char msg_cache[64] = { 0, };
	Draw_image_data background = Draw_get_empty_image();
	Str_data download_size_string = { 0, };
	Str_data upload_size_string = { 0, };

	if(!util_net_usage_init)
		return;

	Util_format_size(Util_net_usage_get_net_download_speed(), &download_size_string);
	Util_format_size(Util_net_usage_get_net_upload_speed(), &upload_size_string);

	//%f expects double.
	char_length = snprintf(msg_cache, sizeof(msg_cache), "NET:");
	if(sizeof(msg_cache) > char_length)
		char_length += snprintf(&msg_cache[char_length], (sizeof(msg_cache) - char_length), "\nDL: %s/s", DEF_STR_NEVER_NULL(&download_size_string));
	if(sizeof(msg_cache) > char_length)
		char_length += snprintf(&msg_cache[char_length], (sizeof(msg_cache) - char_length), "\nUL: %s/s", DEF_STR_NEVER_NULL(&upload_size_string));

	Util_str_free(&download_size_string);
	Util_str_free(&upload_size_string);

	Draw_with_scale_c(msg_cache, NET_USAGE_X, NET_USAGE_Y, FONT_SIZE_NET_USAGE, DEF_DRAW_NORMAL_SCALE_AND_COMPACT, DEF_DRAW_BLACK,
	DRAW_X_ALIGN_RIGHT, DRAW_Y_ALIGN_TOP, NET_USAGE_WIDTH, NET_USAGE_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_WHITE);
}

void Util_net_usage_calculate_thread(void* arg)
{
	(void)arg;
	Handle socket_handle = 0;
	uint32_t size = 0;
	SOCU_StackStatistics stack_old = { 0, };
	SOCU_StackStatistics stack = { 0, };
	DEF_LOG_STRING("Thread started.");

	svcCreateTimer(&util_net_usage_timer_handle, RESET_PULSE);
	svcSetTimer(util_net_usage_timer_handle, 0, DEF_UTIL_MS_TO_NS(1000));
	srvGetServiceHandle(&socket_handle, "soc:U");

	size = sizeof(SOCU_StackStatistics);
	SOCU_GetNetworkOpt_(socket_handle, SOL_CONFIG, NETOPT_STACK_STATISTICS, &stack, &size);

	while(util_net_usage_init)
	{
		uint32_t result = DEF_ERR_OTHER;

		//Update NET usage every 1000ms.
		svcWaitSynchronization(util_net_usage_timer_handle, U64_MAX);

		memcpy(&stack_old, &stack, sizeof(GSPGPU_PerfLog));
		size = sizeof(SOCU_StackStatistics);
		result = SOCU_GetNetworkOpt_(socket_handle, SOL_CONFIG, NETOPT_STACK_STATISTICS, &stack, &size);

		Util_sync_lock(&util_net_usage_mutex, UINT64_MAX);
		if(result == DEF_SUCCESS)
		{
			//Update DL/UL speed.
			if(stack.r_total_size < stack_old.r_total_size || stack.s_total_size < stack_old.s_total_size)
			{
				//Possible stack reset, just use 0 for this update.
				util_net_usage_download_speed = 0;
				util_net_usage_upload_speed = 0;
			}
			else
			{
				util_net_usage_download_speed = (stack.r_total_size - stack_old.r_total_size);
				util_net_usage_upload_speed = (stack.s_total_size - stack_old.s_total_size);
			}
		}
		else
		{
			util_net_usage_download_speed = 0;
			util_net_usage_upload_speed = 0;
		}
		Util_sync_unlock(&util_net_usage_mutex);
	}

	svcCancelTimer(util_net_usage_timer_handle);
	svcCloseHandle(util_net_usage_timer_handle);
	svcCloseHandle(socket_handle);

	DEF_LOG_STRING("Thread exit.");
	threadExit(0);
}
#endif //DEF_NET_USAGE_API_ENABLE
