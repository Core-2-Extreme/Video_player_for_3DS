//Includes.
#include "system/util/util.h"

#include <inttypes.h>
#include <malloc.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "curl/curlver.h"
#include "dav1d/version.h"
#include "lame/lame.h"
#include "libavcodec/version.h"
#include "libavformat/version.h"
#include "libavutil/log.h"
#include "libavutil/version.h"
#include "libswresample/version.h"
#include "libswscale/version.h"
#include "nghttp2/nghttp2ver.h"
#include "openssl/bio.h"
#include "openssl/buffer.h"
#include "openssl/evp.h"
#include "openssl/opensslv.h"
#include "3ds.h"
#include "x264_config.h"
#include "zlib.h"

#include "system/util/err_types.h"
#include "system/util/file.h"
#include "system/util/json.h"
#include "system/util/log.h"
#include "system/util/str.h"
#include "system/util/thread_types.h"

//Defines.
#define SOCKET_BUFFER_SIZE			(uint32_t)(0x40000)		//Buffer size for socket.
#define LINEAR_THRESHOLD_SIZE		(uint32_t)(1000 * 32)
#define HEAP_LOW_CACHE_INTERVAL_MS	(uint32_t)(100)
#define IS_LINEAR_RAM(ptr)			(bool)((ptr >= (void*)OS_FCRAM_VADDR && ptr <= (void*)(OS_FCRAM_VADDR + OS_FCRAM_SIZE)) \
|| (ptr >= (void*)OS_OLD_FCRAM_VADDR && ptr <= (void*)(OS_OLD_FCRAM_VADDR + OS_OLD_FCRAM_SIZE)))
#define GET_STRING_INTERNAL(a)		#a
#define GET_STRING(a)				GET_STRING_INTERNAL(a)

//Typedefs.
//Declared in "openssl/include/crypto/rand_pool.h".
typedef struct RAND_POOL RAND_POOL;

//Prototypes.
extern void memcpy_asm(uint8_t*, uint8_t*, uint32_t);
extern void* __real_malloc(size_t size);
extern void* __real_calloc(size_t items, size_t size);
extern void* __real_realloc(void* ptr, size_t size);
extern void __real_free(void* ptr);
extern void __real__free_r(struct _reent* r, void* ptr);
extern void* __real_memalign(size_t alignment, size_t size);
extern void* __real_linearAlloc(size_t size);
extern void* __real_linearMemAlign(size_t size, size_t alignment);
extern void* __real_linearRealloc(void* mem, size_t size);
extern size_t __real_linearGetSize(void* mem);
extern void __real_linearFree(void* mem);
extern uint32_t __real_linearSpaceFree(void);
//Declared in "openssl/include/crypto/rand_pool.h".
extern size_t __real_ossl_pool_acquire_entropy(RAND_POOL* pool);
extern unsigned char* ossl_rand_pool_add_begin(RAND_POOL* pool, size_t len);
extern int ossl_rand_pool_add_end(RAND_POOL* pool, size_t len, size_t entropy);
extern size_t ossl_rand_pool_entropy_available(RAND_POOL* pool);
static inline bool Util_is_heap_low(void);
static void* Util_realloc_heap_to_linear(void* ptr, size_t size);
static void* Util_realloc_linear_to_heap(void* ptr, size_t size);
static void* memalign_heap_only(size_t align, size_t size);
static void* malloc_heap_only(size_t size);
static void Util_ffmpeg_log(void* ptr, int level, const char* fmt, va_list vl);
void* __wrap_malloc(size_t size);
void* __wrap_calloc(size_t items, size_t size);
void* __wrap_realloc(void* ptr, size_t size);
void __wrap_free(void* ptr);
void __wrap__free_r(struct _reent* r, void* ptr);
void* __wrap_memalign(size_t alignment, size_t size);
void* __wrap_linearAlloc(size_t size);
void* __wrap_linearMemAlign(size_t size, size_t alignment);
void* __wrap_linearRealloc(void* mem, size_t size);
size_t __wrap_linearGetSize(void* mem);
void __wrap_linearFree(void* mem);
size_t __wrap_ossl_pool_acquire_entropy(RAND_POOL* pool);
uint32_t __wrap_linearSpaceFree(void);
void Util_check_core_thread(void* arg);

//Variables.
//Set heap size, rest of RAM will be linear RAM, it should be (1024 * 1024 * n).
uint32_t __ctru_heap_size = (1024 * 1024 * 5);
void* (*memalign_heap)(size_t align, size_t size) = memalign_heap_only;
void* (*malloc_heap)(size_t size) = malloc_heap_only;

static bool util_init = false;
static bool util_platform_init = false;
static bool util_is_heap_low = false;
static bool util_is_core_available[4] = { 0, };
static uint32_t* util_platform_socket_buffer = NULL;
static uint64_t util_is_heap_low_ts = 0;
static LightLock util_linear_alloc_mutex = 1;//Initially unlocked state.
static LightLock util_malloc_mutex = 1;//Initially unlocked state.
static const Util_lib_info util_lib_info[DEF_UTIL_LIB_INFO_COUNT] =
{
	{
		//No version API, version below is based on makefile:
		//export CITRO2D_MAJOR := 1, export CITRO2D_MINOR := 6, export CITRO2D_PATCH := 0
		.name = "citro2d", .ver = "1.6.0",
		.license = "zlib", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/citro2d_custom/b65ecdb01dab02bb95a68c103f84db67e31a783d/LICENSE",
	},
	{
		//No version API, version below is based on makefile:
		//export CITRO3D_MAJOR := 1, export CITRO3D_MINOR := 7, export CITRO3D_PATCH := 1
		.name = "citro3d", .ver = "1.7.1",
		.license = "zlib", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/citro3d_custom/363e7f486401b83b0a75184c83b88d377440d846/LICENSE",
	},
	{
		.name = "curl", .ver = LIBCURL_VERSION,
		.license = "curl", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/curl_for_3DS/d5c3a403762ce06330adecae6a14483357415fc8/LICENSES/curl.txt",
	},
	{
		.name = "dav1d", .ver = (GET_STRING(DAV1D_API_VERSION_MAJOR) "." GET_STRING(DAV1D_API_VERSION_MINOR) "." GET_STRING(DAV1D_API_VERSION_PATCH)),
		.license = "BSD 2-Clause", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/dav1d_for_3DS/3a3514edf8097946faf1d08584a53ca79bc16b5b/COPYING",
	},
	{
		//No version API, version below is based on latest tag "v1.1.0".
		.name = "jsmn", .ver = "1.1.0",
		.license = "MIT", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/jsmn_for_3DS/25647e692c7906b96ffd2b05ca54c097948e879c/LICENSE",
	},
	{
		//No version API, version below is based on commit message "lame: add vanilla lame v3.99.5".
		.name = "LAME", .ver = "3.99.5",
		.license = "LGPLv2 or later", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/libmp3lame_for_3DS/f416c19b3140a8610507ebb60ac7cd06e94472b8/COPYING",
	},
	{
		.name = "libavcodec", .ver = GET_STRING(LIBAVCODEC_VERSION),
		.license = "GPLv3 or later", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/FFmpeg_for_3DS/8eb7f1d08ef8502e87c9a561ab6a26c564319be5/COPYING.GPLv3",
	},
	{
		.name = "libavformat", .ver = GET_STRING(LIBAVFORMAT_VERSION),
		.license = "GPLv3 or later", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/FFmpeg_for_3DS/8eb7f1d08ef8502e87c9a561ab6a26c564319be5/COPYING.GPLv3",
	},
	{
		.name = "libavutil", .ver = GET_STRING(LIBAVUTIL_VERSION),
		.license = "GPLv3 or later", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/FFmpeg_for_3DS/8eb7f1d08ef8502e87c9a561ab6a26c564319be5/COPYING.GPLv3",
	},
	{
		//No version API, version below is based on latest tag "v2.7.1".
		.name = "libctru", .ver = "2.7.1",
		.license = "zlib", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/libctru_custom/dc2ae00d62cf5d6f430f153779511ce1e309e89a/README.md",
	},
	{
		.name = "libswresample", .ver = GET_STRING(LIBSWRESAMPLE_VERSION),
		.license = "GPLv3 or later", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/FFmpeg_for_3DS/8eb7f1d08ef8502e87c9a561ab6a26c564319be5/COPYING.GPLv3",
	},
	{
		.name = "libswscale", .ver = GET_STRING(LIBSWSCALE_VERSION),
		.license = "GPLv3 or later", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/FFmpeg_for_3DS/8eb7f1d08ef8502e87c9a561ab6a26c564319be5/COPYING.GPLv3",
	},
	{
		.name = "nghttp2", .ver = NGHTTP2_VERSION,
		.license = "MIT", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/nghttp2_for_3DS/68cb6900fde14c77f0cd7add0e094a862960eb99/COPYING",
	},
	{
		.name = "OpenSSL", .ver = OPENSSL_FULL_VERSION_STR,
		.license = "Apache 2.0", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/openssl_for_3DS/429f26987a8c901f443543895c6d2dce44c89f88/LICENSE.txt",
	},
	{
		//No version API, version below is based on header comment "stb_image - v2.30 - public domain image loader".
		.name = "stb image", .ver = "2.3.0",
		.license = "Public Domain", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/stb_for_3DS/e58c54262472570c718b1b542d08450b3dd0d7b9/LICENSE",
	},
	{
		//No version API, version below is based on header comment "stb_image_write - v1.16 - public domain".
		.name = "stb image write", .ver = "1.1.6",
		.license = "Public Domain", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/stb_for_3DS/e58c54262472570c718b1b542d08450b3dd0d7b9/LICENSE",
	},
	{
		.name = "x264", .ver = X264_POINTVER,
		.license = "GPLv2 or later", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/x264_for_3DS/8b2d20a6b82d3eb8ba4cf6718d420beb485f8c11/COPYING",
	},
	{
		.name = "zlib", .ver = ZLIB_VERSION,
		.license = "zlib", .full_license_url = "https://raw.githubusercontent.com/Core-2-Extreme/zlib_for_3DS/99623ef7097352da7993ba614161fd6a311e046e/LICENSE",
	},
};

//Code.
static inline bool Util_is_heap_low(void)
{
	bool is_low = true;
	void* ptr = NULL;
	uint64_t now = osGetTime();

	//Return cached result if within cache interval.
	if(Util_get_diff(now, util_is_heap_low_ts, UINT64_MAX) < HEAP_LOW_CACHE_INTERVAL_MS)
		return util_is_heap_low;

	LightLock_Lock(&util_malloc_mutex);
	ptr = __real_malloc(DEF_UTIL_LOW_HEAP_THRESHOLD);
	if(ptr)
		is_low = false;

	__real_free(ptr);
	LightLock_Unlock(&util_malloc_mutex);

	//Update cache.
	util_is_heap_low = is_low;
	util_is_heap_low_ts = now;

	return is_low;
}

static void* Util_realloc_heap_to_linear(void* ptr, size_t size)
{
	//Not portable, but efficient.

	//Previous pointer was on heap, new pointer will be
	//on linear RAM, use linearAlloc() to allocate new pointer
	//then copy old data manually, finally free previous pointer.
	void* new_ptr = linearAlloc(size);
	if(new_ptr)
	{
		uint32_t pointer_size = malloc_usable_size(ptr);

		if(size > pointer_size)
			memcpy_asm((uint8_t*)new_ptr, (uint8_t*)ptr, pointer_size);
		else
			memcpy_asm((uint8_t*)new_ptr, (uint8_t*)ptr, size);

		free(ptr);
	}

	return new_ptr;

	//Portable but need to realloc on heap once
	//so that it may fail if we are running low on heap.

	/*
	//Previous pointer was on heap, new pointer
	//will be on linear RAM, use realloc() to allocate new pointer
	//then use linearAlloc() to allocate linear RAM, copy old data
	//manually, finally free unnecessary pointers.
	void* new_ptr[2] = { NULL, NULL, };

	//Move onto linear RAM.
	LightLock_Lock(&util_malloc_mutex);
	new_ptr[0] = __real_realloc(ptr, size);
	LightLock_Unlock(&util_malloc_mutex);

	if(new_ptr[0])
	{
		new_ptr[1] = linearAlloc(size);
		if(new_ptr[1])
		{
			memcpy(new_ptr[1], new_ptr[0], size);
			free(new_ptr[0]);
			return new_ptr[1];
		}
		else
			return new_ptr[0];
	}
	else
	{
		//Previous pointer was on heap, new pointer
		//will be on heap, just use realloc().
		LightLock_Lock(&util_malloc_mutex);
		new_ptr[0] = __real_realloc(ptr, size);
		LightLock_Unlock(&util_malloc_mutex);

		return new_ptr[0];
	}
	*/
}

static void* Util_realloc_linear_to_heap(void* ptr, size_t size)
{
	//Previous pointer was on linear RAM, new pointer will be
	//on heap, use malloc() to allocate new pointer
	//then copy old data manually, finally free previous pointer.
	void* new_ptr = NULL;

	LightLock_Lock(&util_malloc_mutex);
	new_ptr = __real_malloc(size);
	LightLock_Unlock(&util_malloc_mutex);

	if(new_ptr)
	{
		uint32_t pointer_size = linearGetSize(ptr);

		if(size > pointer_size)
			memcpy_asm((uint8_t*)new_ptr, (uint8_t*)ptr, pointer_size);
		else
			memcpy_asm((uint8_t*)new_ptr, (uint8_t*)ptr, size);

		free(ptr);
	}

	return new_ptr;
}

static void* memalign_heap_only(size_t align, size_t size)
{
	void* ptr = NULL;

	//Alloc memory on heap for some libctru functions (precisely svcCreateMemoryBlock()).
	//Only heap is acceptable here.
	LightLock_Lock(&util_malloc_mutex);
	ptr = __real_memalign(align, size);
	LightLock_Unlock(&util_malloc_mutex);

	return ptr;
}

static void* malloc_heap_only(size_t size)
{
	void* ptr = NULL;

	//Alloc memory on heap for some libctru functions (precisely svcCreateMemoryBlock()).
	//Only heap is acceptable here.
	LightLock_Lock(&util_malloc_mutex);
	ptr = __real_malloc(size);
	LightLock_Unlock(&util_malloc_mutex);

	return ptr;
}

long sysconf(int name)
{
	if(name == _SC_NPROCESSORS_CONF || name == _SC_NPROCESSORS_ONLN)
	{
		uint8_t model = 0;
		CFGU_GetSystemModel(&model);

		if(name == _SC_NPROCESSORS_CONF)
		{
			if(model == CFG_MODEL_N2DSXL || model == CFG_MODEL_N3DS || model == CFG_MODEL_N3DSXL)
				return 4;
			else
				return 2;
		}
		else if(name == _SC_NPROCESSORS_ONLN)
		{
			if(model == CFG_MODEL_N2DSXL || model == CFG_MODEL_N3DS || model == CFG_MODEL_N3DSXL)
				return 2 + Util_is_core_available(2) + Util_is_core_available(3);
			else
				return 2;
		}
		else
			return -1;
	}
	else
		return -1;
}

void* __wrap_malloc(size_t size)
{
	bool is_heap_low = Util_is_heap_low();
	void* ptr = NULL;

	//Alloc memory on linear ram if requested size is greater than threshold
	//or running low on heap to prevent slow down (linear alloc is slow).
	//If allocation failed, try different memory before giving up.
	if(size > LINEAR_THRESHOLD_SIZE || is_heap_low)
	{
		ptr = linearAlloc(size);
		if(!ptr)
		{
			LightLock_Lock(&util_malloc_mutex);
			ptr = __real_malloc(size);
			LightLock_Unlock(&util_malloc_mutex);
		}
	}
	else
	{
		LightLock_Lock(&util_malloc_mutex);
		ptr = __real_malloc(size);
		LightLock_Unlock(&util_malloc_mutex);

		if(!ptr)
			ptr = linearAlloc(size);
	}
	return ptr;
}

void* __wrap_calloc(size_t items, size_t size)
{
	bool is_heap_low = Util_is_heap_low();
	void* ptr = NULL;

	//Alloc memory on linear ram if requested size is greater than threshold
	//or running low on heap to prevent slow down (linear alloc is slow).
	//If allocation failed, try different memory before giving up.
	if((size * items) > LINEAR_THRESHOLD_SIZE || is_heap_low)
	{
		ptr = linearAlloc(size * items);
		if(!ptr)
		{
			LightLock_Lock(&util_malloc_mutex);
			ptr = __real_calloc(items, size);
			LightLock_Unlock(&util_malloc_mutex);
		}
		else
			memset(ptr, 0x00, (size * items));
	}
	else
	{
		LightLock_Lock(&util_malloc_mutex);
		ptr = __real_calloc(items, size);
		LightLock_Unlock(&util_malloc_mutex);

		if(!ptr)
		{
			ptr = linearAlloc(size * items);
			if(ptr)
				memset(ptr, 0x00, (size * items));
		}
	}
	return ptr;
}

void* __wrap_realloc(void* ptr, size_t size)
{
	bool is_heap_low = Util_is_heap_low();
	void* new_ptr = NULL;

	//Alloc memory on linear ram if requested size is greater than threshold,
	//running low on heap or previous pointer is allocated on
	//linear ram to prevent slow down (linear alloc is slow).
	//If allocation failed, try different memory before giving up.
	if(size > LINEAR_THRESHOLD_SIZE || is_heap_low || IS_LINEAR_RAM(ptr))
	{
		if(!ptr || IS_LINEAR_RAM(ptr))
		{
			//Previous pointer was on linear RAM, new pointer will be on linear RAM, just use linearRealloc().
			new_ptr = linearRealloc(ptr, size);
			if(!new_ptr)
				new_ptr = Util_realloc_linear_to_heap(ptr, size);
		}
		else
		{
			new_ptr = Util_realloc_heap_to_linear(ptr, size);
			if(!new_ptr)
			{
				//Previous pointer was on heap, new pointer will be on heap, just use realloc().
				LightLock_Lock(&util_malloc_mutex);
				new_ptr = __real_realloc(ptr, size);
				LightLock_Unlock(&util_malloc_mutex);
			}
		}
	}
	else
	{
		//Previous pointer was on heap, new pointer will be on heap, just use realloc().
		LightLock_Lock(&util_malloc_mutex);
		new_ptr = __real_realloc(ptr, size);
		LightLock_Unlock(&util_malloc_mutex);
		if(!new_ptr)
			new_ptr = Util_realloc_heap_to_linear(ptr, size);
	}

	return new_ptr;
}

void __wrap_free(void* ptr)
{
	if(IS_LINEAR_RAM(ptr))
		linearFree(ptr);
	else
	{
		LightLock_Lock(&util_malloc_mutex);
		__real_free(ptr);
		LightLock_Unlock(&util_malloc_mutex);
	}
}

void __wrap__free_r(struct _reent* r, void* ptr)
{
	if(IS_LINEAR_RAM(ptr))
		linearFree(ptr);
	else
		__real__free_r(r, ptr);
}

void* __wrap_memalign(size_t alignment, size_t size)
{
	bool is_heap_low = Util_is_heap_low();
	void* ptr = NULL;

	//Alloc memory on linear ram if requested size is greater than threshold
	//or running low on heap to prevent slow down (linear alloc is slow).
	//If allocation failed, try different memory before giving up.
	if(size > LINEAR_THRESHOLD_SIZE || is_heap_low)
	{
		ptr = linearMemAlign(size, alignment);
		if(!ptr)
		{
			LightLock_Lock(&util_malloc_mutex);
			ptr = __real_memalign(alignment, size);
			LightLock_Unlock(&util_malloc_mutex);
		}
	}
	else
	{
		LightLock_Lock(&util_malloc_mutex);
		ptr = __real_memalign(alignment, size);
		LightLock_Unlock(&util_malloc_mutex);

		if(!ptr)
			ptr = linearMemAlign(size, alignment);
	}
	return ptr;
}

void* __wrap_linearAlloc(size_t size)
{
	void* pointer = NULL;

	LightLock_Lock(&util_linear_alloc_mutex);
	pointer = __real_linearAlloc(size);
	LightLock_Unlock(&util_linear_alloc_mutex);

	return pointer;
}

void* __wrap_linearMemAlign(size_t size, size_t alignment)
{
	void* pointer = NULL;

	LightLock_Lock(&util_linear_alloc_mutex);
	pointer = __real_linearMemAlign(size, alignment);
	LightLock_Unlock(&util_linear_alloc_mutex);

	return pointer;
}

void* __wrap_linearRealloc(void* mem, size_t size)
{
	void* new_ptr = NULL;

	LightLock_Lock(&util_linear_alloc_mutex);
	if(size == 0)
	{
		__real_linearFree(mem);
		new_ptr = mem;
	}
	else if(!mem)
		new_ptr = __real_linearAlloc(size);
	else
	{
		new_ptr = __real_linearAlloc(size);
		if(new_ptr)
		{
			uint32_t pointer_size = __real_linearGetSize(mem);

			if(size > pointer_size)
				memcpy_asm((uint8_t*)new_ptr, (uint8_t*)mem, pointer_size);
			else
				memcpy_asm((uint8_t*)new_ptr, (uint8_t*)mem, size);

			__real_linearFree(mem);
		}
	}
	LightLock_Unlock(&util_linear_alloc_mutex);

	return new_ptr;
}

size_t __wrap_linearGetSize(void* mem)
{
	size_t size = 0;

	LightLock_Lock(&util_linear_alloc_mutex);
	size = __real_linearGetSize(mem);
	LightLock_Unlock(&util_linear_alloc_mutex);

	return size;
}

void __wrap_linearFree(void* mem)
{
	LightLock_Lock(&util_linear_alloc_mutex);
	__real_linearFree(mem);
	LightLock_Unlock(&util_linear_alloc_mutex);
}

uint32_t __wrap_linearSpaceFree(void)
{
	uint32_t space = 0;

	LightLock_Lock(&util_linear_alloc_mutex);
	space = __real_linearSpaceFree();
	LightLock_Unlock(&util_linear_alloc_mutex);

	return space;
}

size_t __wrap_ossl_pool_acquire_entropy(RAND_POOL *pool)
{
	uint8_t size = 64;
	uint8_t max_try = 32;
	DEF_LOG_STRING("Called");
	for(uint8_t i = 0; i < max_try; i++)
	{
		unsigned char *buffer = ossl_rand_pool_add_begin(pool, size);

		if(buffer)
		{
			if(PS_GenerateRandomBytes(buffer, size) == DEF_SUCCESS)
				ossl_rand_pool_add_end(pool, size, (size * 8));
		}

		DEF_LOG_INT(i);
		if(ossl_rand_pool_entropy_available(pool) > 0)
			break;
	}

	return __real_ossl_pool_acquire_entropy(pool);
}

static void Util_ffmpeg_log(void* ptr, int level, const char* fmt, va_list vl)
{
	(void)ptr;
	(void)level;
	(void)fmt;
	(void)vl;

	// if(level <= AV_LOG_INFO)
	// 	DEF_LOG_VFORMAT(fmt, vl);
}

void Util_platform_init(void* arg)
{
	(void)arg;
	uint32_t result = DEF_ERR_OTHER;
	//Buffer size must be multiple of 0x1000.
	uint32_t buffer_size = ((SOCKET_BUFFER_SIZE / 0x1000) * 0x1000);

	if(util_platform_init)
		return;

	osSetSpeedupEnable(true);

	//Init system modules.
	DEF_LOG_RESULT_SMART(result, fsInit(), (result == DEF_SUCCESS), result);
	DEF_LOG_RESULT_SMART(result, acInit(), (result == DEF_SUCCESS), result);
	DEF_LOG_RESULT_SMART(result, aptInit(), (result == DEF_SUCCESS), result);
	DEF_LOG_RESULT_SMART(result, mcuHwcInit(), (result == DEF_SUCCESS), result);
	DEF_LOG_RESULT_SMART(result, ptmuInit(), (result == DEF_SUCCESS), result);
	DEF_LOG_RESULT_SMART(result, romfsInit(), (result == DEF_SUCCESS), result);
	DEF_LOG_RESULT_SMART(result, cfguInit(), (result == DEF_SUCCESS), result);
	DEF_LOG_RESULT_SMART(result, amInit(), (result == DEF_SUCCESS), result);
	DEF_LOG_RESULT_SMART(result, psInit(), (result == DEF_SUCCESS), result);

	util_platform_socket_buffer = (uint32_t*)memalign_heap(0x1000, buffer_size);
	if(util_platform_socket_buffer)
	{
		DEF_LOG_RESULT_SMART(result, socInit(util_platform_socket_buffer, buffer_size), (result == DEF_SUCCESS), result);
		if(result != DEF_SUCCESS)
		{
			free(util_platform_socket_buffer);
			util_platform_socket_buffer = NULL;
		}
	}
	else
		DEF_LOG_RESULT(memalign_heap, false, 0);

	aptSetSleepAllowed(true);
	DEF_LOG_RESULT_SMART(result, APT_SetAppCpuTimeLimit(30), (result == DEF_SUCCESS), result);

	av_log_set_callback(Util_ffmpeg_log);

	util_platform_init = true;
}

void Util_platform_exit(void* arg)
{
	(void)arg;

	util_platform_init = false;

	fsExit();
	acExit();
	aptExit();
	mcuHwcExit();
	ptmuExit();
	romfsExit();
	cfguExit();
	amExit();
	psExit();
	socExit();
	free(util_platform_socket_buffer);
	util_platform_socket_buffer = NULL;
}

uint32_t Util_init(void)
{
	uint8_t model = 0;
	uint8_t loop = 0;

	if(util_init)
		goto already_inited;

	for(uint8_t i = 0; i < 4; i++)
		util_is_core_available[i] = false;

	CFGU_GetSystemModel(&model);

	//NEW3DS have 4 cores, OLD3DS have 2 cores.
	if(model == CFG_MODEL_N2DSXL || model == CFG_MODEL_N3DS || model == CFG_MODEL_N3DSXL)
		loop = 4;
	else
		loop = 2;

	//Check for core availability.
	for(uint8_t i = 0; i < loop; i++)
	{
		Thread thread = threadCreate(Util_check_core_thread, NULL, DEF_THREAD_STACKSIZE, DEF_THREAD_PRIORITY_NORMAL, i, false);

		if(!thread)
			util_is_core_available[i] = false;
		else
		{
			threadJoin(thread, U64_MAX);
			util_is_core_available[i] = true;
		}

		threadFree(thread);
	}

	util_init = true;
	return DEF_SUCCESS;

	already_inited:
	return DEF_ERR_ALREADY_INITIALIZED;
}

void Util_exit(void)
{
	if(!util_init)
		return;

	util_init = false;
}

uint32_t Util_parse_file(const char* source_data, uint32_t expected_items, Str_data* out_data)
{
	uint32_t result = DEF_ERR_OTHER;
	Str_data start_text = { 0, };
	Str_data end_text = { 0, };

	if(!out_data || expected_items == 0)
		goto invalid_arg;

	for(uint32_t i = 0; i < expected_items; i++)
	{
		result = Util_str_init(&out_data[i]);
		if(result != DEF_SUCCESS)
		{
			DEF_LOG_RESULT(Util_str_init, false, result);
			goto api_failed;
		}
	}

	result = Util_str_init(&start_text);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_init, false, result);
		goto api_failed;
	}

	result = Util_str_init(&end_text);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_init, false, result);
		goto api_failed;
	}

	for (uint32_t i = 0; i < expected_items; i++)
	{
		char* start_pos = NULL;
		char* end_pos = NULL;
		uint32_t copy_length = 0;

		result = Util_str_format(&start_text, "<%" PRIu32 ">", i);
		if(result != DEF_SUCCESS)
		{
			DEF_LOG_RESULT(Util_str_format, false, result);
			goto api_failed;
		}

		result = Util_str_format(&end_text, "</%" PRIu32 ">", i);
		if(result != DEF_SUCCESS)
		{
			DEF_LOG_RESULT(Util_str_format, false, result);
			goto api_failed;
		}

		start_pos = strstr(source_data, start_text.buffer);
		end_pos = strstr(source_data, end_text.buffer);

		if (!start_pos || !end_pos || &start_pos[start_text.length] > end_pos)
		{
			DEF_LOG_FORMAT("Failed to parse file. Error pos: %s%s", start_text.buffer, end_text.buffer);
			result = DEF_ERR_OTHER;
			goto error_other;
		}

		copy_length = (end_pos - &start_pos[start_text.length]);
		copy_length = (uint32_t)Util_min(copy_length, INT32_MAX);
		//We can't get rid of this "int" because "*" specifier expects "int".
		result = Util_str_format(&out_data[i], "%.*s", (int)copy_length, &start_pos[start_text.length]);
		if(result != DEF_SUCCESS)
		{
			DEF_LOG_RESULT(Util_str_format, false, result);
			goto api_failed;
		}
	}

	Util_str_free(&start_text);
	Util_str_free(&end_text);
	return DEF_SUCCESS;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	api_failed:
	error_other:
	for(uint32_t i = 0; i < expected_items; i++)
		Util_str_free(&out_data[i]);

	Util_str_free(&start_text);
	Util_str_free(&end_text);
	return result;
}

uint32_t Util_convert_seconds_to_time(double input_seconds, Str_data* time_string)
{
	uint32_t result = DEF_ERR_OTHER;
	uint32_t hours = 0;
	uint32_t minutes = 0;
	double seconds = 0;

	if(!time_string)
		goto invalid_arg;

	if(isinf(input_seconds) || isnan(input_seconds))
		input_seconds = 0;

	result = Util_str_init(time_string);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_init, false, result);
		goto api_failed;
	}

	hours = ((uint32_t)input_seconds / 3600);
	minutes = (((uint32_t)input_seconds % 3600) / 60);
	seconds = ((uint32_t)input_seconds % 60);
	seconds += (input_seconds - (uint32_t)input_seconds);//ms.

	result = Util_str_format(time_string, "%02" PRIu32 ":%02" PRIu32 ":%04.1f", hours, minutes, seconds);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_format, false, result);
		goto api_failed;
	}

	return DEF_SUCCESS;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	api_failed:
	return result;
}

uint32_t Util_format_size(uint32_t size, Str_data* size_string)
{
	const char unit_list[][3] = { "B", "KB", "MB", "GB", "TB", };
	uint8_t max_loop = DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(unit_list);
	uint32_t result = DEF_ERR_OTHER;

	if(!size_string)
		goto invalid_arg;

	result = Util_str_init(size_string);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_init, false, result);
		goto api_failed;
	}

	if(size < 1000 || max_loop == 1)
		result = Util_str_format(size_string, "%" PRIu32 " %s", (uint32_t)size, unit_list[0]);
	else
	{
		double size_temp = size;

		for(uint8_t i = 1; i < max_loop; i++)
		{
			size_temp /= 1000.0;
			if(size_temp < 1000 || (i + 1) == max_loop)
			{
				result = Util_str_format(size_string, "%.2f %s", size_temp, unit_list[i]);
				break;
			}
		}
	}

	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_format, false, result);
		goto api_failed;
	}

	return DEF_SUCCESS;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	api_failed:
	return result;
}

uint32_t Util_load_msg(const char* file_name, Str_data* out_msg, uint32_t num_of_msg)
{
	uint8_t* fs_buffer = NULL;
	uint32_t read_size = 0;
	uint32_t result = DEF_ERR_OTHER;

	if(!file_name || !out_msg || num_of_msg == 0)
		goto invalid_arg;

	result = Util_file_load_from_rom(file_name, "romfs:/gfx/msg/", &fs_buffer, 0x2000, &read_size);
	if (result != DEF_SUCCESS)
		goto api_failed;

	result = Util_parse_file((char*)fs_buffer, num_of_msg, out_msg);
	if (result != DEF_SUCCESS)
		goto api_failed;

	free(fs_buffer);
	fs_buffer = NULL;
	return DEF_SUCCESS;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	api_failed:
	free(fs_buffer);
	fs_buffer = NULL;
	return result;
}

uint32_t Util_load_json_msg(const char* json_buffer, const char** keys, Str_data* out_msg, uint32_t num_of_array)
{
	uint32_t result = DEF_ERR_OTHER;
	Json_data json = { 0, };

	if(!json_buffer || !keys || !out_msg || num_of_array == 0)
		goto invalid_arg;

	result = Util_json_parse(json_buffer, &json);
	if(result == DEF_SUCCESS)
	{
		Json_extracted_data extracted_data = { 0, };

		for(uint32_t i = 0; i < num_of_array; i++)
		{
			if(!keys[i])
				continue;//We may have valid messages after this, so don't break here.

			result = Util_json_get_data(keys[i], &json, &extracted_data);
			if(result != DEF_SUCCESS)
			{
				DEF_LOG_RESULT(Util_json_get_data, false, result);
				DEF_LOG_STRING(keys[i]);
				break;
			}

			result = Util_str_init(&out_msg[i]);
			if(result != DEF_SUCCESS)
			{
				DEF_LOG_RESULT(Util_str_init, false, result);
				break;
			}

			if(extracted_data.type != JSON_TYPE_STRING)
			{
				//We may have valid messages after this, so don't break here.
				if(extracted_data.type == JSON_TYPE_INVALID)
					DEF_LOG_STRING("Key not found!!!!!");
				else
					DEF_LOG_STRING("Invalid type!!!!!");

				DEF_LOG_STRING(Json_value_type_get_name(extracted_data.type));
				DEF_LOG_STRING(keys[i]);

				result = Util_str_set(&out_msg[i], keys[i]);
			}
			else
				result = Util_str_set(&out_msg[i], (char*)extracted_data.value);

			if(result != DEF_SUCCESS)
				DEF_LOG_RESULT(Util_str_set, false, result);//We may have valid messages after this, so don't break here.

			free(extracted_data.value);
			extracted_data.value = NULL;
		}

		free(extracted_data.value);
		extracted_data.value = NULL;
	}
	else
		DEF_LOG_RESULT(Util_json_parse, false, result);

	Util_json_free(&json);
	return DEF_SUCCESS;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;
}

uint32_t Util_encode_to_escape(const char* text, Str_data* escaped_text)
{
	uint32_t in_text_length = 0;
	uint32_t result = DEF_ERR_OTHER;

	if(!text || !escaped_text)
		goto invalid_arg;

	result = Util_str_init(escaped_text);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_init, false, result);
		goto api_failed;
	}

	in_text_length = strlen(text);
	for(uint32_t i = 0; i < in_text_length; i++)
	{
		if(text[i] == '\n')
			result = Util_str_add(escaped_text, "\\n");
		else if(text[i] == '"')
			result = Util_str_add(escaped_text, "\\\"");
		else if(text[i] == '\\')
			result = Util_str_add(escaped_text, "\\\\");
		else
		{
			const char one_char[2] = { text[i], 0x00 };
			result = Util_str_add(escaped_text, one_char);
		}

		if(result != DEF_SUCCESS)
		{
			DEF_LOG_RESULT(Util_str_add, false, result);
			goto api_failed;
		}
	}

	return DEF_SUCCESS;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	api_failed:
	Util_str_free(escaped_text);
	return result;
}

uint32_t Util_base64_encode(const char* text, Str_data* encoded_text)
{
	uint8_t null_terminator = 0x00;
	int32_t openssl_result = 0;
	int32_t in_text_length = 0;
	uint32_t result = DEF_ERR_OTHER;
	BUF_MEM* ram = NULL;
	BIO* encoder = NULL;
	BIO* encoded_data = NULL;

	if(!text || !encoded_text)
		goto invalid_arg;

	in_text_length = strlen(text);
	if(in_text_length == 0)
		goto invalid_arg;

	result = Util_str_init(encoded_text);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_init, false, result);
		goto api_failed;
	}

	encoder = BIO_new(BIO_f_base64());
	if(!encoder)
	{
		DEF_LOG_RESULT(BIO_new, false, 0);
		goto openssl_api_failed;
	}

	encoded_data = BIO_new(BIO_s_mem());
	if(!encoded_data)
	{
		DEF_LOG_RESULT(BIO_new, false, 0);
		goto openssl_api_failed;
	}

	BIO_set_flags(encoder, BIO_FLAGS_BASE64_NO_NL);
	encoder = BIO_push(encoder, encoded_data);

	openssl_result = BIO_write(encoder, text, in_text_length);
	if(openssl_result != in_text_length)
	{
		DEF_LOG_RESULT(BIO_write, false, openssl_result);
		goto openssl_api_failed;
	}

	openssl_result = BIO_flush(encoder);
	if(openssl_result != 1)
	{
		DEF_LOG_RESULT(BIO_flush, false, openssl_result);
		goto openssl_api_failed;
	}

	//Add NULL terminator.
	openssl_result = BIO_write(encoded_data, &null_terminator, sizeof(null_terminator));
	if(openssl_result != sizeof(null_terminator))
	{
		DEF_LOG_RESULT(BIO_write, false, openssl_result);
		goto openssl_api_failed;
	}

	openssl_result = BIO_get_mem_ptr(encoder, &ram);
	if(openssl_result != 1)
	{
		DEF_LOG_RESULT(BIO_get_mem_ptr, false, openssl_result);
		goto openssl_api_failed;
	}

	result = Util_str_set(encoded_text, ram->data);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_set, false, result);
		goto api_failed;
	}

	BIO_free_all(encoder);
	return DEF_SUCCESS;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	api_failed:
	BIO_free_all(encoder);
	Util_str_free(encoded_text);
	return result;

	openssl_api_failed:
	BIO_free_all(encoder);
	Util_str_free(encoded_text);
	return DEF_ERR_OPENSSL_RETURNED_NOT_SUCCESS;
}

uint32_t Util_base64_decode(const char* encoded_text, Str_data* text)
{
	int32_t openssl_result = 0;
	int32_t in_text_length = 0;
	int32_t out_text_length = 0;
	uint32_t result = DEF_ERR_OTHER;
	BIO* decoder = NULL;
	BIO* encoded_data = NULL;
	char* decoded = NULL;

	if(!encoded_text || !text)
		goto invalid_arg;

	in_text_length = strlen(encoded_text);
	if(in_text_length == 0)
		goto invalid_arg;

	out_text_length = ((in_text_length / 4) * 3);
	out_text_length++;//+1 for NULL terminator.
	decoded = (char*)malloc(out_text_length);
	if(!decoded)
		goto out_of_memory;

	result = Util_str_init(text);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_init, false, result);
		goto api_failed;
	}

	decoder = BIO_new(BIO_f_base64());
	if(!decoder)
	{
		DEF_LOG_RESULT(BIO_new, false, 0);
		goto openssl_api_failed;
	}

	encoded_data = BIO_new_mem_buf(encoded_text, in_text_length);
	if(!encoded_data)
	{
		DEF_LOG_RESULT(BIO_new_mem_buf, false, 0);
		goto openssl_api_failed;
	}

	BIO_set_flags(decoder, BIO_FLAGS_BASE64_NO_NL);
	decoder = BIO_push(decoder, encoded_data);

	//1 byte is reserved for NULL terminator.
	openssl_result = BIO_read(decoder, decoded, (out_text_length - 1));
	if(openssl_result < 0)
	{
		DEF_LOG_RESULT(BIO_read, false, openssl_result);
		goto openssl_api_failed;
	}

	//Add NULL terminator.
	decoded[openssl_result] = 0x00;

	result = Util_str_set(text, decoded);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_str_set, false, result);
		goto api_failed;
	}

	BIO_free_all(decoder);
	free(decoded);
	return DEF_SUCCESS;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	out_of_memory:
	return DEF_ERR_OUT_OF_MEMORY;

	api_failed:
	BIO_free_all(decoder);
	free(decoded);
	Util_str_free(text);
	return result;

	openssl_api_failed:
	BIO_free_all(decoder);
	free(decoded);
	Util_str_free(text);
	return DEF_ERR_OPENSSL_RETURNED_NOT_SUCCESS;
}

uint32_t Util_check_free_linear_space(void)
{
	return linearSpaceFree();
}

uint32_t Util_check_free_ram(void)
{
	//Put this array on static area so that we don't need to fly our stack.
	static uint8_t* malloc_check[1024] = { 0, };
	uint32_t index = 0;
	uint32_t alloc_size = (1000 * 16000);
	uint32_t alloced_size = 0;

	for (uint32_t i = 0; i < 1024; i++)
		malloc_check[i] = NULL;

	//Block malloc operation while we are checking for available heap size.
	LightLock_Lock(&util_malloc_mutex);
	while(true)
	{
		if(index == 1024)
			break;

		malloc_check[index] = (uint8_t*)__real_malloc(alloc_size);
		if (malloc_check[index])
		{
			alloced_size += alloc_size;
			index++;
		}
		else
		{
			if(alloc_size == 1)
				break;//Out of memory.

			alloc_size /= 2;
		}
	}

	for (uint32_t i = 0; i < index; i++)
		__real_free(malloc_check[i]);

	LightLock_Unlock(&util_malloc_mutex);

	return alloced_size;//Return free bytes.
}

bool Util_is_core_available(uint8_t core_id)
{
	if(!util_init)
		return false;
	if(core_id > 3)
		return false;
	else
		return util_is_core_available[core_id];
}

void Util_sleep(uint64_t us)
{
	svcSleepThread(us * 1000);
}

int64_t Util_min(int64_t value_0, int64_t value_1)
{
	return (value_0 > value_1 ? value_1 : value_0);
}

int64_t Util_max(int64_t value_0, int64_t value_1)
{
	return (value_0 > value_1 ? value_0 : value_1);
}

double Util_min_d(double value_0, double value_1)
{
	return (value_0 > value_1 ? value_1 : value_0);
}

double Util_max_d(double value_0, double value_1)
{
	return (value_0 > value_1 ? value_0 : value_1);
}

uint64_t Util_get_diff(uint64_t new_value, uint64_t old_value, uint64_t max_value)
{
	if(new_value >= old_value)
		return (new_value - old_value);
	else
		return ((max_value - (old_value - new_value)) + 1);
}

const Util_lib_info* Util_get_lib_info(void)
{
	return util_lib_info;
}

void Util_check_core_thread(void* arg)
{
	(void)arg;
	threadExit(0);
}
