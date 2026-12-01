//Includes.
#include "system/draw/draw.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "system/draw/exfont.h"
#include "system/util/converter_types.h"
#include "system/util/cpu_usage.h"
#include "system/util/err_types.h"
#include "system/util/hid.h"
#include "system/util/log.h"
#include "system/util/str.h"
#include "system/util/sync.h"
#include "system/util/util.h"
#include "system/util/watch.h"

//Defines.
#define TOP_BOX_X					(double)(0)		//Box X offset for top UI in px.
#define TOP_BOX_Y					(double)(0)		//Box Y offset for top UI in px.
#define TOP_BOX_WIDTH				(double)(400)	//Box width for top UI in px.
#define TOP_BOX_HEIGHT				(double)(15)	//Box height for top UI in px.

#define TOP_ITEM_SPACE_X			(double)(0)		//Element spacing for top UI (for X direction) in px.
#define TOP_ITEM_SPACE_Y			(double)(0)		//Element spacing for top UI (for Y direction) in px.
#define TOP_ITEM_HEIGHT				(double)(15)	//Element height for top UI in px.
#define TOP_STATUS_WIDTH			(double)(295)	//Element width for top UI status (for X direction) in px.
#define TOP_BATTERY_CHARGE_WIDTH	(double)(20)	//Element width for top UI battery charging icon in px.
#define TOP_BATTERY_WIDTH			(double)(30)	//Element width for top UI battery icon in px.
	#define TOP_BATTERY_LEVEL_WIDTH		(double)(20)//Element width for top UI battery level drawing area in px.
	#define TOP_BATTERY_LEVEL_HEIGHT	(double)(9)	//Element height for top UI battery level drawing area in px.
	#define TOP_BATTERY_LEVEL_OFFSET_X	(double)(7)	//Offset relative to battery icon (for X direction) in px.
	#define TOP_BATTERY_LEVEL_OFFSET_Y	(double)(3)	//Offset relative to battery icon (for Y direction) in px.
#define TOP_ICON_WIDTH				(double)(15)	//Element width for other top UI icons in px.

#define BOT_BOX_X					(double)(0)		//Box X offset for bottom UI in px.
#define BOT_BOX_Y					(double)(225)	//Box Y offset for bottom UI in px.
#define BOT_BOX_WIDTH				(double)(320)	//Box width for bottom UI in px.
#define BOT_BOX_HEIGHT				(double)(15)	//Box height for bottom UI in px.

#define DEBUG_BOX_X					(double)(0)		//Box X offset for debug info in px.
#define DEBUG_BOX_Y					(double)(40)	//Box Y offset for debug info in px.
// #define DEBUG_BOX_WIDTH				(double)(300)	//Box width for debug info in px.
// #define DEBUG_BOX_HEIGHT			(double)(170)	//Box height for debug info in px.

#define DEBUG_ITEM_SPACE_X			(double)(0)		//Element spacing for debug info (for X direction) in px.
#define DEBUG_ITEM_SPACE_Y			(double)(0)		//Element spacing for debug info (for Y direction) in px.
#define DEBUG_ITEM_WIDTH			(double)(300)	//Element width for debug info in px.
#define DEBUG_ITEM_HEIGHT			(double)(10)	//Element height for debug info in px.

#define FONT_SIZE_STATUS			(float)(13.50)	//Font size for status messages in px.
#define FONT_SIZE_BATTERY_LEVEL		(float)(12.75)	//Font size for battery level in px.
#define FONT_SIZE_BACK				(float)(22.50)	//Font size for back button icon in px.
#define FONT_SIZE_DEBUG_INFO		(float)(10.50)	//Font size for debug info in px.

#define BATTERY_LEVEL_MAX			(uint8_t)(100)	//Maximum battery level in %.
#define BATTERY_LEVEL_STEP			(uint8_t)(5)	//Each texture represents this much battery level in %.

#define TOP_LCD_WIDTH				(uint16_t)(400)	//Top LCD width.
#define BOT_LCD_WIDTH				(uint16_t)(320)	//Bottom LCD width.
#define LCD_WIDTH(lcd)				(uint16_t)((lcd == DRAW_SCREEN_BOTTOM) ? BOT_LCD_WIDTH : TOP_LCD_WIDTH)		//LCD width for specified LCD.
#define LCD_HEIGHT					(uint16_t)(240)	//Top height.

//Typedefs.
//Define shorter state name for hid state.
typedef enum
{
	NP = HID_STATE_NOT_PRESSED,
	PR = HID_STATE_PRESSED,
	PD = HID_STATE_PRESSED_DONE,
	HE = HID_STATE_HELD,
	HD = HID_STATE_HELD_DONE,
	PE = HID_STATE_PENDING,
} Short_hid_state;

DEF_LOG_ENUM_DEBUG
(
	Short_hid_state,
	NP,
	PR,
	PD,
	HE,
	HD,
	PE
)

//Prototypes.
extern void memcpy_asm(uint8_t*, uint8_t*, uint32_t);
static inline uint32_t Draw_convert_to_pos(uint32_t height, uint32_t width, uint32_t img_height, uint32_t img_width, uint8_t pixel_size);
static uint32_t Draw_get_min_texture_size(uint32_t width_or_height);
static bool Draw_apply_crop(Tex3DS_SubTexture* sub_texture, float texture_width, float texture_height, float x_start, float x_end, float y_start, float y_end);
static void Draw_internal(const char* text, float x, float y, float base_size, float x_scale, float y_scale, float x_space_scale,
float y_space_scale, uint32_t abgr8888, Draw_text_align_x x_align, Draw_text_align_y y_align, float box_size_x,
float box_size_y, Draw_background texture_position, void* background_image, uint32_t texture_abgr8888);
static void Draw_texture_internal(C2D_Image image, uint32_t abgr8888, float x, float y, float x_size, float y_size, float angle, float center_x, float center_y);

//Variables.
static bool util_draw_init = false;
static bool util_draw_sheet_texture_free[DEF_DRAW_MAX_NUM_OF_SPRITE_SHEETS] = { 0, };
static bool util_draw_is_800px = false;
static bool util_draw_is_3d = false;
static bool util_draw_is_refresh_needed = false;
static double util_draw_frametime = 0;
static uint32_t util_draw_rendered_frames = 0;
static uint32_t util_draw_rendered_frames_cache = 0;
static uint64_t util_draw_reset_fps_counter_time = 0;
static Draw_screen util_draw_current_screen = DRAW_SCREEN_INVALID;
static Sync_data util_draw_need_refresh_mutex = { 0, };
static C3D_RenderTarget* util_draw_screen[3] = { 0, };
static C2D_SpriteSheet util_draw_sheet_texture[DEF_DRAW_MAX_NUM_OF_SPRITE_SHEETS] = { 0, };
static TickCounter util_draw_frame_time_stopwatch = { 0, };
static Draw_image_data util_draw_wifi_icon_image[9] = { 0, };
static Draw_image_data util_draw_battery_level_icon_image[21] = { 0, };
static Draw_image_data util_draw_battery_charge_icon_image[1] = { 0, };
static Draw_image_data util_draw_eco_image[2] = { 0, };
static Draw_image_data util_draw_bot_ui = { 0, };
static Draw_image_data util_draw_empty_image = { 0, };

//Code.
uint32_t Draw_init(bool wide, bool _3d)
{
	uint32_t result = DEF_ERR_OTHER;
	C2D_Image texture_cache[32] = { 0, };

	if(util_draw_init)
		goto already_inited;

	gfxInitDefault();
	gfxSet3D(false);
	gfxSetWide(false);
	util_draw_is_800px = false;
	util_draw_is_3d = false;
	util_draw_is_refresh_needed = false;
	result = Util_sync_create(&util_draw_need_refresh_mutex, SYNC_TYPE_NON_RECURSIVE_MUTEX);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Util_sync_create, false, result);
		goto error_other;
	}

	if(wide)
		gfxSetWide(wide);
	else if(_3d)
		gfxSet3D(_3d);

	if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 1.5))
	{
		result = DEF_ERR_OTHER;
		DEF_LOG_RESULT(C3D_Init, false, result);
		goto error_other;
	}

	if(!C2D_Init(C2D_DEFAULT_MAX_OBJECTS * 1.5))
	{
		result = DEF_ERR_OTHER;
		DEF_LOG_RESULT(C2D_Init, false, result);
		goto error_other;
	}

	C2D_Prepare();
	util_draw_screen[DRAW_SCREEN_TOP_LEFT] = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
	util_draw_screen[DRAW_SCREEN_BOTTOM] = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
	util_draw_screen[DRAW_SCREEN_TOP_RIGHT] = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
	if(!util_draw_screen[DRAW_SCREEN_TOP_LEFT] || !util_draw_screen[DRAW_SCREEN_BOTTOM]
	|| !util_draw_screen[DRAW_SCREEN_TOP_RIGHT])
	{
		result = DEF_ERR_OTHER;
		DEF_LOG_RESULT(C2D_CreateScreenTarget, false, result);
		goto error_other;
	}

	C2D_TargetClear(util_draw_screen[DRAW_SCREEN_TOP_LEFT], C2D_Color32f(0, 0, 0, 0));
	C2D_TargetClear(util_draw_screen[DRAW_SCREEN_BOTTOM], C2D_Color32f(0, 0, 0, 0));
	C2D_TargetClear(util_draw_screen[DRAW_SCREEN_TOP_RIGHT], C2D_Color32f(0, 0, 0, 0));

	for (uint32_t i = 0; i < DEF_DRAW_MAX_NUM_OF_SPRITE_SHEETS; i++)
		util_draw_sheet_texture_free[i] = true;

	osTickCounterStart(&util_draw_frame_time_stopwatch);

	result = Draw_load_texture("romfs:/gfx/draw/wifi_signal.t3x", 0, texture_cache, 0, 9);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Draw_load_texture, false, result);
		goto error_other;
	}
	for(uint8_t i = 0; i < DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(util_draw_wifi_icon_image); i++)
		util_draw_wifi_icon_image[i].c2d = texture_cache[i];

	result = Draw_load_texture("romfs:/gfx/draw/battery_level.t3x", 1, texture_cache, 0, 21);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Draw_load_texture, false, result);
		goto error_other;
	}
	for(uint8_t i = 0; i < DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(util_draw_battery_level_icon_image); i++)
		util_draw_battery_level_icon_image[i].c2d = texture_cache[i];

	result = Draw_load_texture("romfs:/gfx/draw/battery_charge.t3x", 2, texture_cache, 0, 1);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Draw_load_texture, false, result);
		goto error_other;
	}
	for(uint8_t i = 0; i < DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(util_draw_battery_charge_icon_image); i++)
		util_draw_battery_charge_icon_image[i].c2d = texture_cache[i];

	result = Draw_load_texture("romfs:/gfx/draw/eco.t3x", 3, texture_cache, 0, 2);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Draw_load_texture, false, result);
		goto error_other;
	}
	for(uint8_t i = 0; i < DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(util_draw_eco_image); i++)
		util_draw_eco_image[i].c2d = texture_cache[i];

	result = Draw_load_texture("romfs:/gfx/draw/square.t3x", 4, texture_cache, 0, 1);
	if(result != DEF_SUCCESS)
	{
		DEF_LOG_RESULT(Draw_load_texture, false, result);
		goto error_other;
	}

	util_draw_bot_ui.c2d = texture_cache[0];
	util_draw_empty_image.c2d = texture_cache[0];
	util_draw_reset_fps_counter_time = osGetTime() + 1000;
	util_draw_is_800px = wide;
	util_draw_is_3d = _3d;
	util_draw_current_screen = DRAW_SCREEN_INVALID;

	util_draw_init = true;
	return DEF_SUCCESS;

	already_inited:
	return DEF_ERR_ALREADY_INITIALIZED;

	error_other:
	C2D_Fini();
	C3D_Fini();
	Util_sync_destroy(&util_draw_need_refresh_mutex);
	return result;
}

uint32_t Draw_reinit(bool wide, bool _3d)
{
	if(!util_draw_init)
		goto not_inited;

	//Without calling gspWaitForVBlank() twice before calling C3D_Fini(), it may hang in C3D_Fini().
	//Not sure why.
	gspWaitForVBlank();
	gspWaitForVBlank();
	C2D_Fini();
	C3D_Fini();

	gfxSet3D(false);
	gfxSetWide(false);
	util_draw_is_800px = false;
	util_draw_is_3d = false;

	if(wide)
		gfxSetWide(wide);
	else if(_3d)
		gfxSet3D(_3d);

	if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 1.5))
	{
		DEF_LOG_RESULT(C3D_Init, false, DEF_ERR_OTHER);
		goto error_other;
	}

	if(!C2D_Init(C2D_DEFAULT_MAX_OBJECTS * 1.5))
	{
		DEF_LOG_RESULT(C2D_Init, false, DEF_ERR_OTHER);
		goto error_other;
	}

	C2D_Prepare();
	util_draw_screen[DRAW_SCREEN_TOP_LEFT] = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
	util_draw_screen[DRAW_SCREEN_BOTTOM] = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
	util_draw_screen[DRAW_SCREEN_TOP_RIGHT] = C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT);
	if(!util_draw_screen[DRAW_SCREEN_TOP_LEFT] || !util_draw_screen[DRAW_SCREEN_BOTTOM]
	|| !util_draw_screen[DRAW_SCREEN_TOP_RIGHT])
	{
		DEF_LOG_RESULT(C2D_CreateScreenTarget, false, DEF_ERR_OTHER);
		goto error_other;
	}

	util_draw_is_800px = wide;
	util_draw_is_3d = _3d;
	return DEF_SUCCESS;

	not_inited:
	return DEF_ERR_NOT_INITIALIZED;

	error_other:
	util_draw_init = false;
	C2D_Fini();
	C3D_Fini();
	Util_sync_destroy(&util_draw_need_refresh_mutex);
	return DEF_ERR_OTHER;
}

void Draw_exit(void)
{
	if(!util_draw_init)
		return;

	for (uint32_t i = 0; i < DEF_DRAW_MAX_NUM_OF_SPRITE_SHEETS; i++)
		Draw_free_texture(i);

	util_draw_init = false;

	//Without calling gspWaitForVBlank() twice before calling C3D_Fini(), it may hang in C3D_Fini().
	//Not sure why.
	gspWaitForVBlank();
	gspWaitForVBlank();
	C2D_Fini();
	C3D_Fini();
	gfxExit();
	Util_sync_destroy(&util_draw_need_refresh_mutex);
}

bool Draw_is_800px_mode(void)
{
	if(!util_draw_init)
		return false;
	else
		return util_draw_is_800px;
}

bool Draw_is_3d_mode(void)
{
	if(!util_draw_init)
		return false;
	else
		return util_draw_is_3d;
}

bool Draw_is_refresh_needed(void)
{
	bool is_needed = false;

	if(!util_draw_init)
		return false;

	Util_sync_lock(&util_draw_need_refresh_mutex, UINT64_MAX);
	is_needed = util_draw_is_refresh_needed;
	Util_sync_unlock(&util_draw_need_refresh_mutex);

	return is_needed;
}

void Draw_set_refresh_needed(bool is_refresh_needed)
{
	if(!util_draw_init)
		return;

	Util_sync_lock(&util_draw_need_refresh_mutex, UINT64_MAX);
	util_draw_is_refresh_needed = is_refresh_needed;
	Util_sync_unlock(&util_draw_need_refresh_mutex);
}

double Draw_query_frametime(void)
{
	if(!util_draw_init)
		return 0;
	else
		return util_draw_frametime;
}

double Draw_query_fps(void)
{
	if(!util_draw_init)
		return 0;
	else
		return util_draw_rendered_frames;
}

uint32_t Draw_texture_init(Draw_image_data* image, uint16_t width, uint16_t height, Raw_pixel color_format)
{
	uint8_t pixel_size = 0;
	uint16_t tex_width = 0;
	uint16_t tex_height = 0;
	GPU_TEXCOLOR color = GPU_RGBA8;

	if(!util_draw_init)
		goto not_inited;

	if(!image || width == 0 || width > DEF_DRAW_MAX_TEXTURE_SIZE || height == 0 || height > DEF_DRAW_MAX_TEXTURE_SIZE
	|| (color_format != RAW_PIXEL_ABGR8888 && color_format != RAW_PIXEL_BGR888 && color_format != RAW_PIXEL_RGB565LE))
		goto invalid_arg;

	tex_width = Draw_get_min_texture_size(width);
	tex_height = Draw_get_min_texture_size(height);
	if(color_format == RAW_PIXEL_ABGR8888)
	{
		pixel_size = 4;
		color = GPU_RGBA8;
	}
	else if(color_format == RAW_PIXEL_BGR888)
	{
		pixel_size = 3;
		color = GPU_RGB8;
	}
	else if(color_format == RAW_PIXEL_RGB565LE)
	{
		pixel_size = 2;
		color = GPU_RGB565;
	}

	image->subtex = (Tex3DS_SubTexture*)linearAlloc(sizeof(Tex3DS_SubTexture));
	image->c2d.tex = (C3D_Tex*)linearAlloc(sizeof(C3D_Tex));
	if(!image->subtex || !image->c2d.tex)
		goto out_of_linear_memory;

	if (!C3D_TexInit(image->c2d.tex, tex_width, tex_height, color))
	{
		DEF_LOG_RESULT(C3D_TexInit, false, DEF_ERR_OUT_OF_LINEAR_MEMORY);
		goto out_of_linear_memory;
	}

	image->c2d.subtex = image->subtex;
	memset(image->c2d.tex->data, 0x00, (tex_width * tex_height * pixel_size));
	C3D_TexSetFilter(image->c2d.tex, GPU_LINEAR, GPU_LINEAR);
	image->c2d.tex->border = 0x00FFFFFF;
	C3D_TexSetWrap(image->c2d.tex, GPU_CLAMP_TO_EDGE, GPU_CLAMP_TO_EDGE);

	return DEF_SUCCESS;

	not_inited:
	return DEF_ERR_NOT_INITIALIZED;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	out_of_linear_memory:
	free(image->subtex);
	free(image->c2d.tex);
	image->subtex = NULL;
	image->c2d.tex = NULL;
	return DEF_ERR_OUT_OF_LINEAR_MEMORY;
}

void Draw_texture_free(Draw_image_data* image)
{
	if(!util_draw_init)
		return;

	if(!image)
		return;

	if(image->c2d.tex)
	{
		free(image->c2d.tex->data);
		image->c2d.tex->data = NULL;
	}

	free(image->c2d.tex);
	free(image->subtex);
	image->c2d.tex = NULL;
	image->c2d.subtex = NULL;
	image->subtex = NULL;
}

uint32_t Draw_texture_set_data_direct(Draw_image_data* image, uint8_t* raw_image, uint16_t pic_width, uint16_t pic_height)
{
	uint8_t pixel_size = 0;
	int16_t copy_size = 0;
#if DEF_DRAW_DMA_ENABLE
	uint32_t dma_result = 0;
	Handle dma_handle = 0;
	DmaConfig dma_config = { 0, };
#else
	uint32_t tex_offset = 0;
	uint32_t buffer_offset = 0;
#endif //DEF_DRAW_DMA_ENABLE

	if(!util_draw_init)
		goto not_inited;

	if(!image || !image->subtex || !image->c2d.tex || !raw_image || pic_width > DEF_DRAW_MAX_TEXTURE_SIZE || pic_width == 0
	|| pic_height > DEF_DRAW_MAX_TEXTURE_SIZE || pic_height == 0 || pic_width > image->c2d.tex->width || pic_height > image->c2d.tex->height
	|| (image->c2d.tex->fmt != GPU_RGBA8 && image->c2d.tex->fmt != GPU_RGB8 && image->c2d.tex->fmt != GPU_RGB565))
		goto invalid_arg;

	if(image->c2d.tex->fmt == GPU_RGBA8)
		pixel_size = 4;
	else if(image->c2d.tex->fmt == GPU_RGB8)
		pixel_size = 3;
	else if(image->c2d.tex->fmt == GPU_RGB565)
		pixel_size = 2;

	image->subtex->width = pic_width;
	image->subtex->height = pic_height;
	image->subtex->left = 0.0;
	image->subtex->top = 1.0;
	image->subtex->right = (pic_width / (float)image->c2d.tex->width);
	image->subtex->bottom = (1 - (pic_height / (float)image->c2d.tex->height));
	image->c2d.subtex = image->subtex;

	copy_size = pic_width * 8 * pixel_size;

#if DEF_DRAW_DMA_ENABLE
	dmaConfigInitDefault(&dma_config);

	//It should be DMACFG_USE_DST_CONFIG and dma_config.dstCfg instead of dma_config.srcCfg
	//as we want to set stride for texture buffer (but DMACFG_USE_DST_CONFIG and dstCfg didn't work).
	//Maybe library names it wrong or I misunderstand something.
	dma_config.flags |= DMACFG_USE_SRC_CONFIG;
	dma_config.srcCfg.allowedAlignments = (8 | 4 | 2 | 1);
	dma_config.srcCfg.burstSize = copy_size;
	dma_config.srcCfg.burstStride = (image->c2d.tex->width * pixel_size * 8);
	dma_config.srcCfg.transferSize = dma_config.srcCfg.burstSize;
	dma_config.srcCfg.transferStride = dma_config.srcCfg.burstStride;

	dma_result = svcStartInterProcessDma(&dma_handle, CUR_PROCESS_HANDLE, (uint32_t)image->c2d.tex->data,
	CUR_PROCESS_HANDLE, (uint32_t)raw_image, pic_width * pic_height * pixel_size, &dma_config);

	if(dma_result == DEF_SUCCESS)
		svcWaitSynchronization(dma_handle, INT64_MAX);

	svcCloseHandle(dma_handle);
#else
	for(uint32_t i = 0; i < pic_height / 8; i ++)
	{
		memcpy_asm(&((uint8_t*)image->c2d.tex->data)[tex_offset], &raw_image[buffer_offset], copy_size);
		tex_offset += image->c2d.tex->width * pixel_size * 8;
		buffer_offset += copy_size;
	}
#endif //DEF_DRAW_DMA_ENABLE

	C3D_TexFlush(image->c2d.tex);

	return DEF_SUCCESS;

	not_inited:
	return DEF_ERR_NOT_INITIALIZED;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;
}

uint32_t Draw_texture_set_data(Draw_image_data* image, uint8_t* raw_image, uint32_t pic_width, uint32_t pic_height, uint32_t width_offset, uint32_t height_offset)
{
	bool is_x_max_odd = false;
	uint8_t pixel_size = 0;
	uint8_t increase_list_x_offset = 0;
	uint8_t increase_list_y_offset = 0;
	uint16_t increase_list_x[4] = { 0, };
	uint16_t increase_list_y[8] = { 0, };
	uint32_t x_max = 0;
	uint32_t y_max = 0;
	uint32_t c3d_pos = 0;
	uint32_t c3d_offset = 0;

	if(!util_draw_init)
		goto not_inited;

	if(!image || !image->subtex || !image->c2d.tex || !raw_image || pic_width == 0 || pic_height == 0
	|| width_offset > pic_width || height_offset > pic_height || image->c2d.tex->width == 0 || image->c2d.tex->height == 0
	|| (image->c2d.tex->fmt != GPU_RGBA8 && image->c2d.tex->fmt != GPU_RGB8 && image->c2d.tex->fmt != GPU_RGB565))
		goto invalid_arg;

	if(image->c2d.tex->fmt == GPU_RGBA8)
		pixel_size = 4;
	else if(image->c2d.tex->fmt == GPU_RGB8)
		pixel_size = 3;
	else if(image->c2d.tex->fmt == GPU_RGB565)
		pixel_size = 2;

	increase_list_x[0] = (4 * pixel_size);
	increase_list_x[1] = (12 * pixel_size);
	increase_list_x[2] = (4 * pixel_size);
	increase_list_x[3] = (44 * pixel_size);

	increase_list_y[0] = (2 * pixel_size);
	increase_list_y[1] = (6 * pixel_size);
	increase_list_y[2] = (2 * pixel_size);
	increase_list_y[3] = (22 * pixel_size);
	increase_list_y[4] = (2 * pixel_size);
	increase_list_y[5] = (6 * pixel_size);
	increase_list_y[6] = (2 * pixel_size);
	increase_list_y[7] = (((image->c2d.tex->width * 8) - 42) * pixel_size);

	y_max = pic_height - height_offset;
	x_max = pic_width - width_offset;
	if (image->c2d.tex->height < y_max)
		y_max = image->c2d.tex->height;
	if (image->c2d.tex->width < x_max)
		x_max = image->c2d.tex->width;

	image->subtex->width = (uint16_t)x_max;
	image->subtex->height = (uint16_t)y_max;
	image->subtex->left = 0.0;
	image->subtex->top = 1.0;
	image->subtex->right = (x_max / (float)image->c2d.tex->width);
	image->subtex->bottom = (1 - (y_max / (float)image->c2d.tex->height));
	image->c2d.subtex = image->subtex;

	if((x_max % 2) != 0)
	{
		x_max--;
		is_x_max_odd = true;
	}

	if(pixel_size == 2)
	{
		for(uint32_t k = 0; k < y_max; k++)
		{
			for(uint32_t i = 0; i < x_max; i += 2)
			{
				uint32_t src_offset = Draw_convert_to_pos((k + height_offset), (i + width_offset), pic_height, pic_width, pixel_size);
				uint32_t* dst = (uint32_t*)(&((uint8_t*)image->c2d.tex->data)[c3d_pos + c3d_offset]);
				uint32_t* src = (uint32_t*)(&raw_image[src_offset]);

				*dst = *src;

				c3d_pos += increase_list_x[increase_list_x_offset];
				increase_list_x_offset++;
				if(increase_list_x_offset >= DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(increase_list_x))
					increase_list_x_offset = 0;
			}

			if(is_x_max_odd)
			{
				//Copy last 1 pixel (for this row).
				uint32_t src_offset = Draw_convert_to_pos((k + height_offset), (x_max + width_offset), pic_height, pic_width, pixel_size);
				uint32_t* dst = (uint32_t*)(&((uint8_t*)image->c2d.tex->data)[c3d_pos + c3d_offset]);
				uint32_t* src = (uint32_t*)(&raw_image[src_offset]);

				*((uint16_t*)dst) = *((uint16_t*)src);
			}

			increase_list_x_offset = 0;
			c3d_pos = 0;

			c3d_offset += increase_list_y[increase_list_y_offset];
			increase_list_y_offset++;
			if(increase_list_y_offset >= DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(increase_list_y))
				increase_list_y_offset = 0;
		}
	}
	else if(pixel_size == 3)
	{
		for(uint32_t k = 0; k < y_max; k++)
		{
			for(uint32_t i = 0; i < x_max; i += 2)
			{
				uint32_t src_offset = Draw_convert_to_pos((k + height_offset), (i + width_offset), pic_height, pic_width, pixel_size);
				uint32_t* dst = (uint32_t*)(&((uint8_t*)image->c2d.tex->data)[c3d_pos + c3d_offset]);
				uint32_t* src = (uint32_t*)(&raw_image[src_offset]);

				*dst = *src;

				dst++;
				src++;
				*((uint16_t*)dst) = *((uint16_t*)src);

				c3d_pos += increase_list_x[increase_list_x_offset];
				increase_list_x_offset++;
				if(increase_list_x_offset >= DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(increase_list_x))
					increase_list_x_offset = 0;
			}

			if(is_x_max_odd)
			{
				//Copy last 1 pixel (for this row).
				uint32_t src_offset = Draw_convert_to_pos((k + height_offset), (x_max + width_offset), pic_height, pic_width, pixel_size);
				uint32_t* dst = (uint32_t*)(&((uint8_t*)image->c2d.tex->data)[c3d_pos + c3d_offset]);
				uint32_t* src = (uint32_t*)(&raw_image[src_offset]);

				*((uint16_t*)dst) = *((uint16_t*)src);
				((uint8_t*)dst)[2] = ((uint8_t*)src)[2];
			}

			increase_list_x_offset = 0;
			c3d_pos = 0;

			c3d_offset += increase_list_y[increase_list_y_offset];
			increase_list_y_offset++;
			if(increase_list_y_offset >= DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(increase_list_y))
				increase_list_y_offset = 0;
		}
	}
	else if(pixel_size == 4)
	{
		for(uint32_t k = 0; k < y_max; k++)
		{
			for(uint32_t i = 0; i < x_max; i += 2)
			{
				uint32_t src_offset = Draw_convert_to_pos((k + height_offset), (i + width_offset), pic_height, pic_width, pixel_size);
				uint32_t* dst = (uint32_t*)(&((uint8_t*)image->c2d.tex->data)[c3d_pos + c3d_offset]);
				uint32_t* src = (uint32_t*)(&raw_image[src_offset]);

				*dst = *src;

				dst++;
				src++;
				*dst = *src;

				c3d_pos += increase_list_x[increase_list_x_offset];
				increase_list_x_offset++;
				if(increase_list_x_offset >= DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(increase_list_x))
					increase_list_x_offset = 0;
			}

			if(is_x_max_odd)
			{
				//Copy last 1 pixel (for this row).
				uint32_t src_offset = Draw_convert_to_pos((k + height_offset), (x_max + width_offset), pic_height, pic_width, pixel_size);
				uint32_t* dst = (uint32_t*)(&((uint8_t*)image->c2d.tex->data)[c3d_pos + c3d_offset]);
				uint32_t* src = (uint32_t*)(&raw_image[src_offset]);

				*dst = *src;
			}

			increase_list_x_offset = 0;
			c3d_pos = 0;

			c3d_offset += increase_list_y[increase_list_y_offset];
			increase_list_y_offset++;
			if(increase_list_y_offset >= DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(increase_list_y))
				increase_list_y_offset = 0;
		}
	}

	C3D_TexFlush(image->c2d.tex);

	return DEF_SUCCESS;

	not_inited:
	return DEF_ERR_NOT_INITIALIZED;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;
}

void Draw_texture_set_filter(Draw_image_data* image, bool filter)
{
	if(!util_draw_init)
		return;

	if(!image || !image->c2d.tex)
		return;

	if(filter)
		C3D_TexSetFilter(image->c2d.tex, GPU_LINEAR, GPU_LINEAR);
	else
		C3D_TexSetFilter(image->c2d.tex, GPU_NEAREST, GPU_NEAREST);
}

uint32_t Draw_large_texture_init(Draw_large_image_data* large_image, uint32_t width, uint32_t height, Raw_pixel color_format)
{
	uint16_t loop = 0;
	uint32_t width_offset = 0;
	uint32_t height_offset = 0;
	uint32_t result = DEF_ERR_OTHER;

	if(!util_draw_init)
		goto not_inited;

	if(!large_image || width == 0 || height == 0)
		goto invalid_arg;

	//Calculate how many textures we need.
	while(true)
	{
		uint32_t texture_width = Draw_get_min_texture_size(width - width_offset);
		uint32_t texture_height = Draw_get_min_texture_size(height - height_offset);

		loop++;

		//Update offset.
		width_offset += texture_width;
		if(width_offset >= width)
		{
			width_offset = 0;
			height_offset += texture_height;
			if(height_offset >= height)
				break;//Done.
		}
	}

	width_offset = 0;
	height_offset = 0;

	//Init parameters.
	large_image->image_width = 0;
	large_image->image_height = 0;
	large_image->num_of_images = 0;
	large_image->images = (Draw_image_data*)malloc(sizeof(Draw_image_data) * loop);
	if(!large_image->images)
		goto out_of_memory;

	//Init textures.
	for(uint32_t i = 0; i < loop; i++)
	{
		uint32_t texture_width = Draw_get_min_texture_size(width - width_offset);
		uint32_t texture_height = Draw_get_min_texture_size(height - height_offset);

		result = Draw_texture_init(&large_image->images[i], texture_width, texture_height, color_format);
		if(result != DEF_SUCCESS)
		{
			DEF_LOG_RESULT(Draw_texture_init, false, result);
			goto error_other;
		}

		large_image->num_of_images++;

		//Update offset.
		width_offset += texture_width;
		if(width_offset >= width)
		{
			width_offset = 0;
			height_offset += texture_height;
		}
	}

	return DEF_SUCCESS;

	not_inited:
	return DEF_ERR_NOT_INITIALIZED;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	out_of_memory:
	Draw_large_texture_free(large_image);
	return DEF_ERR_OUT_OF_LINEAR_MEMORY;

	error_other:
	Draw_large_texture_free(large_image);
	return result;
}

void Draw_large_texture_free(Draw_large_image_data* large_image)
{
	if(!util_draw_init)
		return;

	if(!large_image || !large_image->images)
		return;

	for(uint16_t i = 0; i < large_image->num_of_images; i++)
		Draw_texture_free(&large_image->images[i]);

	large_image->image_width = 0;
	large_image->image_height = 0;
	large_image->num_of_images = 0;
	free(large_image->images);
	large_image->images = NULL;
}

uint32_t Draw_large_texture_set_data(Draw_large_image_data* large_image, uint8_t* raw_image, uint32_t pic_width, uint32_t pic_height, bool use_direct)
{
	uint32_t result = DEF_ERR_OTHER;

	if(!util_draw_init)
		goto not_inited;

	if(!large_image || !large_image->images || large_image->num_of_images == 0 || !raw_image || pic_width == 0 || pic_height == 0)
		goto invalid_arg;

	large_image->image_width = pic_width;
	large_image->image_height = pic_height;

	if(use_direct)
	{
		result = Draw_texture_set_data_direct(&large_image->images[0], raw_image, pic_width, pic_height);
		if(result != DEF_SUCCESS)
		{
			DEF_LOG_RESULT(Draw_texture_set_data_direct, false, result);
			goto error_other;
		}
	}
	else
	{
		uint32_t width_offset = 0;
		uint32_t height_offset = 0;

		for(uint16_t i = 0; i < large_image->num_of_images; i++)
		{
			if(pic_width > width_offset && pic_height > height_offset)
			{
				result = Draw_texture_set_data(&large_image->images[i], raw_image, pic_width, pic_height, width_offset, height_offset);
				if(result != DEF_SUCCESS)
				{
					DEF_LOG_RESULT(Draw_texture_set_data, false, result);
					goto error_other;
				}
			}
			else
			{
				//Picture size is smaller than current offset, set nothing.
			}

			//Update offset.
			width_offset += large_image->images[i].c2d.tex->width;
			if(width_offset >= pic_width)
			{
				width_offset = 0;
				height_offset += large_image->images[i].c2d.tex->height;
			}
		}
	}

	return DEF_SUCCESS;

	not_inited:
	return DEF_ERR_NOT_INITIALIZED;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	error_other:
	return result;
}

void Draw_large_texture_set_filter(Draw_large_image_data* large_image, bool filter)
{
	if(!util_draw_init)
		return;

	if(!large_image || !large_image->images)
		return;

	for(uint16_t i = 0; i < large_image->num_of_images; i++)
		Draw_texture_set_filter(&large_image->images[i], filter);
}

Draw_image_data Draw_get_empty_image(void)
{
	return util_draw_empty_image;
}

void Draw_get_text_size(const char* text, float base_size, float x_scale, float y_scale, float x_space_scale, float y_space_scale, double* out_text_size_x, double* out_text_size_y)
{
	uint32_t array_count = 0;
	uint32_t length = 0;
	float width = 0, height = 0, y_offset = 0, used_x = 0, used_x_max = 0, used_y_max = 0;
	Exfont_one_char* part_text = NULL;

	if(!util_draw_init)
		return;

	if(!text)
		return;

	length = strlen(text);
	if(length == 0)
		return;

	length++;
	part_text = (Exfont_one_char*)malloc(sizeof(Exfont_one_char) * length);
	if(!part_text)
		return;

	Exfont_text_parse(text, part_text, (length - 1), &array_count);

	for (uint32_t i = 0; i < array_count; i++)
	{
		if (part_text[i].buffer[0] == 0x0)
			break;//EOF.
		else if (part_text[i].buffer[0] == 0xA)
		{
			//New line.
			height = ((base_size * y_scale) + (base_size * y_space_scale));
			if(height > used_y_max)
				used_y_max = height;

			y_offset += used_y_max;
			used_y_max = 0;
			used_x = 0;
			continue;
		}

		Exfont_draw_get_text_size(&part_text[i], base_size, x_scale, y_scale, &width, &height);
		used_x += (width + (base_size * x_space_scale));
		if(used_x > used_x_max)
			used_x_max = used_x;
		if(height > used_y_max)
			used_y_max = height;
	}

	*out_text_size_x = used_x_max;
	*out_text_size_y = y_offset + used_y_max;
	free(part_text);
	part_text = NULL;
}

void Draw_c(const char* text, float x, float y, float base_size, uint32_t abgr8888)
{
	Draw_internal(text, x, y, base_size, DEF_DRAW_NORMAL_SCALE_AND_SPACE, abgr8888, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_TOP, 0, 0, DRAW_BACKGROUND_NONE, NULL, DEF_DRAW_NO_COLOR);
}

void Draw(const Str_data* text, float x, float y, float base_size, uint32_t abgr8888)
{
	if(!Util_str_has_data(text))
		return;

	Draw_internal(text->buffer, x, y, base_size, DEF_DRAW_NORMAL_SCALE_AND_SPACE, abgr8888, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_TOP, 0, 0, DRAW_BACKGROUND_NONE, NULL, DEF_DRAW_NO_COLOR);
}

void Draw_align_c(const char* text, float x, float y, float base_size, uint32_t abgr8888, Draw_text_align_x x_align, Draw_text_align_y y_align, float box_size_x, float box_size_y)
{
	Draw_internal(text, x, y, base_size, DEF_DRAW_NORMAL_SCALE_AND_SPACE, abgr8888, x_align, y_align, box_size_x, box_size_y, DRAW_BACKGROUND_NONE, NULL, DEF_DRAW_NO_COLOR);
}

void Draw_align(const Str_data* text, float x, float y, float base_size, uint32_t abgr8888, Draw_text_align_x x_align, Draw_text_align_y y_align, float box_size_x, float box_size_y)
{
	if(!Util_str_has_data(text))
		return;

	Draw_internal(text->buffer, x, y, base_size, DEF_DRAW_NORMAL_SCALE_AND_SPACE, abgr8888, x_align, y_align, box_size_x, box_size_y, DRAW_BACKGROUND_NONE, NULL, DEF_DRAW_NO_COLOR);
}

void Draw_with_crop_c(const char* text, float x, float y, float base_size, uint32_t abgr8888, Draw_text_align_x x_align, Draw_text_align_y y_align, float box_size_x, float box_size_y)
{
	Draw_internal(text, x, y, base_size, DEF_DRAW_NORMAL_SCALE_AND_SPACE, abgr8888, x_align, y_align, box_size_x, box_size_y, DRAW_BACKGROUND_ENTIRE_BOX_CROP, NULL, DEF_DRAW_NO_COLOR);
}

void Draw_with_crop(const Str_data* text, float x, float y, float base_size, uint32_t abgr8888, Draw_text_align_x x_align, Draw_text_align_y y_align, float box_size_x, float box_size_y)
{
	if(!Util_str_has_data(text))
		return;

	Draw_internal(text->buffer, x, y, base_size, DEF_DRAW_NORMAL_SCALE_AND_SPACE, abgr8888, x_align, y_align, box_size_x, box_size_y, DRAW_BACKGROUND_ENTIRE_BOX_CROP, NULL, DEF_DRAW_NO_COLOR);
}

void Draw_with_background_c(const char* text, float x, float y, float base_size, uint32_t abgr8888, Draw_text_align_x x_align, Draw_text_align_y y_align,
float box_size_x, float box_size_y, Draw_background texture_position, Draw_image_data* background_image, uint32_t texture_abgr8888)
{
	Draw_internal(text, x, y, base_size, DEF_DRAW_NORMAL_SCALE_AND_SPACE, abgr8888, x_align, y_align, box_size_x, box_size_y, texture_position, background_image, texture_abgr8888);
}

void Draw_with_background(const Str_data* text, float x, float y, float base_size, uint32_t abgr8888, Draw_text_align_x x_align, Draw_text_align_y y_align,
float box_size_x, float box_size_y, Draw_background texture_position, Draw_image_data* background_image, uint32_t texture_abgr8888)
{
	if(!Util_str_has_data(text))
		return;

	Draw_internal(text->buffer, x, y, base_size, DEF_DRAW_NORMAL_SCALE_AND_SPACE, abgr8888, x_align, y_align, box_size_x, box_size_y, texture_position, background_image, texture_abgr8888);
}

void Draw_with_scale_c(const char* text, float x, float y, float base_size, float x_scale, float y_scale, float x_space_scale, float y_space_scale, uint32_t abgr8888,
Draw_text_align_x x_align, Draw_text_align_y y_align, float box_size_x, float box_size_y, Draw_background texture_position, Draw_image_data* background_image, uint32_t texture_abgr8888)
{
	Draw_internal(text, x, y, base_size, x_scale, y_scale, x_space_scale, y_space_scale, abgr8888, x_align, y_align, box_size_x, box_size_y, texture_position, background_image, texture_abgr8888);
}

void Draw_with_scale(const Str_data* text, float x, float y, float base_size, float x_scale, float y_scale, float x_space_scale, float y_space_scale, uint32_t abgr8888,
Draw_text_align_x x_align, Draw_text_align_y y_align, float box_size_x, float box_size_y, Draw_background texture_position, Draw_image_data* background_image, uint32_t texture_abgr8888)
{
	if(!Util_str_has_data(text))
		return;

	Draw_internal(text->buffer, x, y, base_size, x_scale, y_scale, x_space_scale, y_space_scale, abgr8888, x_align, y_align, box_size_x, box_size_y, texture_position, background_image, texture_abgr8888);
}

Draw_visibility Draw_visibility_check(double x, double width, double x_valid_start,
double x_valid_end, double y, double height, double y_valid_start, double y_valid_end)
{
	double x_end = (x + width);
	double y_end = (y + height);

	if(!util_draw_init)
		return DRAW_VISIBILITY_INVALID;
	else if((x >= x_valid_start && x <= x_valid_end) && (x_end >= x_valid_start && x_end <= x_valid_end)
	&& (y >= y_valid_start && y <= y_valid_end) && (y_end >= y_valid_start && y_end <= y_valid_end))
		return DRAW_VISIBILITY_FULLY_VISIBLE;
	else if((x >= x_valid_start && x <= x_valid_end) || (x_end >= x_valid_start && x_end <= x_valid_end)
	|| (y >= y_valid_start && y <= y_valid_end) || (y_end >= y_valid_start && y_end <= y_valid_end))
		return DRAW_VISIBILITY_PARTIALLY_VISIBLE;
	else if((x <= x_valid_start && x_end >= x_valid_end) && (y <= y_valid_start && y_end >= y_valid_end))
		return DRAW_VISIBILITY_PARTIALLY_VISIBLE;//Element is larger than valid drawing area.
	else
		return DRAW_VISIBILITY_INVISIBLE;
}

uint32_t Draw_get_free_sheet_num(void)
{
	if(!util_draw_init)
		return UINT32_MAX;

	for(uint32_t i = 0; i < DEF_DRAW_MAX_NUM_OF_SPRITE_SHEETS; i++)
	{
		if(util_draw_sheet_texture_free[i])
			return i;
	}
	return UINT32_MAX;
}

uint32_t Draw_load_texture(const char* file_path, uint32_t sheet_map_num, C2D_Image return_image[], uint32_t start_num, uint32_t num_of_array)
{
	size_t num_of_images = 0;

	if(!file_path || sheet_map_num >= DEF_DRAW_MAX_NUM_OF_SPRITE_SHEETS || !return_image
	|| num_of_array == 0 || !util_draw_sheet_texture_free[sheet_map_num])
		goto invalid_arg;

	util_draw_sheet_texture[sheet_map_num] = C2D_SpriteSheetLoad(file_path);
	if (!util_draw_sheet_texture[sheet_map_num])
	{
		DEF_LOG_RESULT(C2D_SpriteSheetLoad, false, DEF_ERR_OTHER);
		DEF_LOG_FORMAT("Couldn't load texture file: %s", file_path);
		goto error_other;
	}

	num_of_images = C2D_SpriteSheetCount(util_draw_sheet_texture[sheet_map_num]);
	if (num_of_array < num_of_images)
		goto out_of_memory;

	for (uint32_t i = 0; i < num_of_images; i++)
		return_image[start_num + i] = C2D_SpriteSheetGetImage(util_draw_sheet_texture[sheet_map_num], i);

	util_draw_sheet_texture_free[sheet_map_num] = false;
	return DEF_SUCCESS;

	invalid_arg:
	return DEF_ERR_INVALID_ARG;

	error_other:
	return DEF_ERR_OTHER;

	out_of_memory:
	return DEF_ERR_OUT_OF_MEMORY;
}

void Draw_free_texture(uint32_t sheet_map_num)
{
	if(!util_draw_init)
		return;

	if(sheet_map_num < DEF_DRAW_MAX_NUM_OF_SPRITE_SHEETS)
	{
		if (util_draw_sheet_texture[sheet_map_num])
		{
			C2D_SpriteSheetFree(util_draw_sheet_texture[sheet_map_num]);
			util_draw_sheet_texture[sheet_map_num] = NULL;
		}
		util_draw_sheet_texture_free[sheet_map_num] = true;
	}
}

void Draw_top_ui(bool is_eco, bool is_charging, uint8_t wifi_signal, double battery_level, const char* message)
{
	uint8_t max_wifi_signal = 0;
	uint8_t max_battery_texture = 0;
	uint8_t battery_texture = 0;
	double draw_x = 0;
	double draw_y = 0;
	double battery_level_x = 0;
	double battery_level_y = 0;
	Draw_image_data background = Draw_get_empty_image();
	Str_data temp = { 0, };

	if(!util_draw_init)
		return;

	max_wifi_signal = (DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(util_draw_wifi_icon_image) - 1);
	if(wifi_signal >= max_wifi_signal)
		wifi_signal = max_wifi_signal;

	battery_texture = ((uint8_t)battery_level / BATTERY_LEVEL_STEP);
	max_battery_texture = (DEF_UTIL_ARRAY_NUM_OF_ELEMENTS(util_draw_battery_level_icon_image) - 1);
	if(battery_texture >= max_battery_texture)
		battery_texture = max_battery_texture;

	Util_str_init(&temp);

	Draw_texture(&background, DEF_DRAW_BLACK, TOP_BOX_X, TOP_BOX_Y, TOP_BOX_WIDTH, TOP_BOX_HEIGHT);

	draw_x = (TOP_BOX_X + TOP_ITEM_SPACE_X);
	draw_y = (TOP_BOX_Y + TOP_ITEM_SPACE_Y);
	if(message)
		Draw_c(message, draw_x, draw_y, FONT_SIZE_STATUS, DEF_DRAW_LIME);

	draw_x += (TOP_STATUS_WIDTH + TOP_ITEM_SPACE_X);
	if (is_charging)
		Draw_texture(&util_draw_battery_charge_icon_image[0], DEF_DRAW_NO_COLOR, draw_x, draw_y, TOP_BATTERY_CHARGE_WIDTH, TOP_ITEM_HEIGHT);

	draw_x += (TOP_BATTERY_CHARGE_WIDTH + TOP_ITEM_SPACE_X);
	Draw_texture(&util_draw_battery_level_icon_image[battery_texture], DEF_DRAW_NO_COLOR, draw_x, draw_y, TOP_BATTERY_WIDTH, TOP_ITEM_HEIGHT);

	battery_level_x = (draw_x + TOP_BATTERY_LEVEL_OFFSET_X);
	battery_level_y = (draw_y + TOP_BATTERY_LEVEL_OFFSET_Y);
	if(battery_level >= BATTERY_LEVEL_MAX)
		Util_str_format(&temp, "%" PRIu8, BATTERY_LEVEL_MAX);
	else
		Util_str_format(&temp, "%.1f", battery_level);

	Draw_align(&temp, battery_level_x, battery_level_y, FONT_SIZE_BATTERY_LEVEL, DEF_DRAW_BLACK,
	DRAW_X_ALIGN_CENTER, DRAW_Y_ALIGN_CENTER, TOP_BATTERY_LEVEL_WIDTH, TOP_BATTERY_LEVEL_HEIGHT);

	draw_x += (TOP_BATTERY_WIDTH + TOP_ITEM_SPACE_X);
	Draw_texture(&util_draw_eco_image[is_eco], DEF_DRAW_NO_COLOR, draw_x, draw_y, TOP_ICON_WIDTH, TOP_ITEM_HEIGHT);

	draw_x += (TOP_ICON_WIDTH + TOP_ITEM_SPACE_X);
	Draw_texture(&util_draw_wifi_icon_image[wifi_signal], DEF_DRAW_NO_COLOR, draw_x, draw_y, TOP_ICON_WIDTH, TOP_ITEM_HEIGHT);

	Util_str_free(&temp);
}

void Draw_bot_ui(void)
{
	if(!util_draw_init)
		return;

	Draw_with_background_c("▽", BOT_BOX_X, BOT_BOX_Y, FONT_SIZE_BACK, DEF_DRAW_WHITE, DRAW_X_ALIGN_CENTER, DRAW_Y_ALIGN_CENTER,
	BOT_BOX_WIDTH, BOT_BOX_HEIGHT, DRAW_BACKGROUND_ENTIRE_BOX, &util_draw_bot_ui, DEF_DRAW_BLACK);
}

void Draw_debug_info(bool is_night, uint32_t free_ram, uint32_t free_linear_ram)
{
	uint32_t color = DEF_DRAW_BLACK;
	double draw_x = 0;
	double draw_y = 0;
	Draw_image_data background = Draw_get_empty_image();
	Str_data temp = { 0, };
	//Reduce stack usage.
	static Hid_info key = { 0, };

	if(!util_draw_init)
		return;

	Util_hid_query_key_state(&key);
	Util_str_init(&temp);

	if (is_night)
		color = DEF_DRAW_WHITE;

	draw_x = (DEBUG_BOX_X + DEBUG_ITEM_SPACE_X);
	draw_y = (DEBUG_BOX_Y + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "A:%s (%" PRIu16 ", %" PRIu32 "ms) B:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.a.state),
	key.a.click_count, key.a.held_ms, Short_hid_state_get_name((Short_hid_state)key.b.state), key.b.click_count, key.b.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "X:%s (%" PRIu16 ", %" PRIu32 "ms) Y:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.x.state),
	key.x.click_count, key.x.held_ms, Short_hid_state_get_name((Short_hid_state)key.y.state), key.y.click_count, key.y.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "L:%s (%" PRIu16 ", %" PRIu32 "ms) R:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.l.state),
	key.l.click_count, key.l.held_ms, Short_hid_state_get_name((Short_hid_state)key.r.state), key.r.click_count, key.r.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "ZL:%s (%" PRIu16 ", %" PRIu32 "ms) ZR:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.zl.state),
	key.zl.click_count, key.zl.held_ms, Short_hid_state_get_name((Short_hid_state)key.zr.state), key.zr.click_count, key.zr.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "C↓:%s (%" PRIu16 ", %" PRIu32 "ms) C→:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.c_down.state),
	key.c_down.click_count, key.c_down.held_ms, Short_hid_state_get_name((Short_hid_state)key.c_right.state), key.c_right.click_count, key.c_right.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "C↑:%s (%" PRIu16 ", %" PRIu32 "ms) C←:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.c_up.state),
	key.c_up.click_count, key.c_up.held_ms, Short_hid_state_get_name((Short_hid_state)key.c_left.state), key.c_left.click_count, key.c_left.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "D↓:%s (%" PRIu16 ", %" PRIu32 "ms) D→:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.d_down.state),
	key.d_down.click_count, key.d_down.held_ms, Short_hid_state_get_name((Short_hid_state)key.d_right.state), key.d_right.click_count, key.d_right.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "D↑:%s (%" PRIu16 ", %" PRIu32 "ms) D←:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.d_up.state),
	key.d_up.click_count, key.d_up.held_ms, Short_hid_state_get_name((Short_hid_state)key.d_left.state), key.d_left.click_count, key.d_left.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "CS↓:%s (%" PRIu16 ", %" PRIu32 "ms) CS→:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.cs_down.state),
	key.cs_down.click_count, key.cs_down.held_ms, Short_hid_state_get_name((Short_hid_state)key.cs_right.state), key.cs_right.click_count, key.cs_right.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "CS↑:%s (%" PRIu16 ", %" PRIu32 "ms) CS←:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.cs_up.state),
	key.cs_up.click_count, key.cs_up.held_ms, Short_hid_state_get_name((Short_hid_state)key.cs_left.state), key.cs_left.click_count, key.cs_left.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "START:%s (%" PRIu16 ", %" PRIu32 "ms) SELECT:%s (%" PRIu16 ", %" PRIu32 "ms)", Short_hid_state_get_name((Short_hid_state)key.start.state),
	key.start.click_count, key.start.held_ms, Short_hid_state_get_name((Short_hid_state)key.select.state), key.select.click_count, key.select.held_ms);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "TOUCH:%s (%" PRIu16 ", %" PRIu32 "ms) XY:%" PRIi16 ", %" PRIi16, Short_hid_state_get_name((Short_hid_state)key.touch.state),
	key.touch.click_count, key.touch.held_ms, key.touch_x, key.touch_y);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	//%f expects double.
	Util_str_format(&temp, "CPU:%.3fms GPU:%.3fms", (double)C3D_GetProcessingTime(), (double)C3D_GetDrawingTime());
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "Frametime:%.4fms", util_draw_frametime);
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "RAM:%.3fMB", (free_ram / 1000.0 / 1000.0));
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "Linear RAM:%.3fMB", (free_linear_ram / 1000.0 / 1000.0));
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	draw_y += (DEBUG_ITEM_HEIGHT + DEBUG_ITEM_SPACE_Y);
	Util_str_format(&temp, "Watch:%" PRIu32 "/%" PRIu32 "(%.1f%%)", Util_watch_get_total_usage(),
	DEF_WATCH_MAX_VARIABLES, ((double)Util_watch_get_total_usage() / DEF_WATCH_MAX_VARIABLES * 100));
	Draw_with_background(&temp, draw_x, draw_y, FONT_SIZE_DEBUG_INFO, color, DRAW_X_ALIGN_LEFT, DRAW_Y_ALIGN_CENTER,
	DEBUG_ITEM_WIDTH, DEBUG_ITEM_HEIGHT, DRAW_BACKGROUND_UNDER_TEXT, &background, DEF_DRAW_WEAK_LIME);

	Util_str_free(&temp);
}

Draw_image_data* Draw_get_bot_ui_button(void)
{
	return &util_draw_bot_ui;
}

void Draw_texture(Draw_image_data* image, uint32_t abgr8888, float x, float y, float x_size, float y_size)
{
	Draw_texture_with_rotation(image, abgr8888, x, y, x_size, y_size, 0, 0, 0);
}

void Draw_texture_with_rotation(Draw_image_data* image, uint32_t abgr8888, float x, float y, float x_size, float y_size, float angle, float center_x, float center_y)
{
	if(!util_draw_init)
		return;

	if(!image || !image->c2d.tex)
		return;

	image->x = x;
	image->y = y;
	image->x_size = x_size;
	image->y_size = y_size;
	Draw_texture_internal(image->c2d, abgr8888, x, y, x_size, y_size, angle, center_x, center_y);
}

void Draw_texture_with_crop(Draw_image_data* image, uint32_t abgr8888, float x, float y, float x_size, float y_size, float angle,
float center_x, float center_y, float crop_x_start, float crop_x_end, float crop_y_start, float crop_y_end)
{
	Tex3DS_SubTexture subtex = { 0, };

	if(!util_draw_init)
		return;

	if(!image || !image->c2d.tex || !image->c2d.subtex)
		return;

	//Crop it (if necessary).
	memcpy(&subtex, image->c2d.subtex, sizeof(Tex3DS_SubTexture));
	if(Draw_apply_crop(&subtex, image->c2d.tex->width, image->c2d.tex->height, crop_x_start, crop_x_end, crop_y_start, crop_y_end))
	{
		//Save old sub texture.
		const Tex3DS_SubTexture* old_subtex = image->c2d.subtex;

		//Swap sub texture.
		image->c2d.subtex = &subtex;
		Draw_texture_with_rotation(image, abgr8888, x, y, x_size, y_size, angle, center_x, center_y);

		//Restore sub texture.
		image->c2d.subtex = old_subtex;
	}
	else
		Draw_texture_with_rotation(image, abgr8888, x, y, x_size, y_size, angle, center_x, center_y);
}

void Draw_large_texture(Draw_large_image_data* large_image, uint32_t abgr8888, float x, float y, float x_size, float y_size)
{
	Draw_large_texture_with_crop(large_image, abgr8888, x, y, x_size, y_size, 0, UINT32_MAX, 0, UINT32_MAX);
}

void Draw_large_texture_with_crop(Draw_large_image_data* large_image, uint32_t abgr8888, float x, float y,
float x_size, float y_size, float crop_x_start, float crop_x_end, float crop_y_start, float crop_y_end)
{
	uint32_t width_offset = 0;
	uint32_t height_offset = 0;
	float x_offset = x;
	float y_offset = y;
	float cropped_width = 0;
	float cropped_height = 0;

	if(!util_draw_init)
		return;

	if(!large_image || !large_image->images || large_image->num_of_images == 0
	|| large_image->image_width == 0 || large_image->image_height == 0)
		return;

	//Calculate width and height after cropping.
	for(uint16_t i = 0; i < large_image->num_of_images; i++)
	{
		if(large_image->images[i].c2d.tex)
		{
			float x_start = Util_min_d(Util_max_d(0, (crop_x_start - width_offset)), large_image->images[i].c2d.tex->width);
			float x_end = Util_min_d(Util_max_d(0, (crop_x_end - width_offset)), large_image->images[i].c2d.tex->width);
			float y_start = Util_min_d(Util_max_d(0, (crop_y_start - height_offset)), large_image->images[i].c2d.tex->height);
			float y_end = Util_min_d(Util_max_d(0, (crop_y_end - height_offset)), large_image->images[i].c2d.tex->height);

			//Update offset.
			width_offset += large_image->images[i].c2d.tex->width;
			if(height_offset == 0)
				cropped_width += (x_end - x_start);

			if(width_offset >= large_image->image_width)
			{
				cropped_height += (y_end - y_start);
				height_offset += large_image->images[i].c2d.tex->height;
			}
		}
	}

	width_offset = 0;
	height_offset = 0;

	//Check for invalid cropping.
	if(cropped_width <= 0 || cropped_width > large_image->image_width)
	{
		cropped_width = large_image->image_width;
		crop_x_start = 0;
		crop_x_end = large_image->image_width;
	}
	if(cropped_height <= 0 || cropped_height > large_image->image_height)
	{
		cropped_height = large_image->image_height;
		crop_y_start = 0;
		crop_y_end = large_image->image_height;
	}

	//Draw it.
	for(uint16_t i = 0; i < large_image->num_of_images; i++)
	{
		if(large_image->images[i].c2d.tex)
		{
			float x_start = Util_min_d(Util_max_d(0, (crop_x_start - width_offset)), large_image->images[i].c2d.tex->width);
			float x_end = Util_min_d(Util_max_d(0, (crop_x_end - width_offset)), large_image->images[i].c2d.tex->width);
			float y_start = Util_min_d(Util_max_d(0, (crop_y_start - height_offset)), large_image->images[i].c2d.tex->height);
			float y_end = Util_min_d(Util_max_d(0, (crop_y_end - height_offset)), large_image->images[i].c2d.tex->height);
			float width_factor = ((x_end - x_start) / cropped_width);
			float height_factor = ((y_end - y_start) / cropped_height);
			float draw_width = (x_size * width_factor);
			float draw_height = (y_size * height_factor);

			Draw_texture_with_crop(&large_image->images[i], abgr8888, x_offset, y_offset,
			draw_width, draw_height, 0, 0, 0, x_start, x_end, y_start, y_end);

			//Update offset.
			width_offset += large_image->images[i].c2d.tex->width;
			x_offset += draw_width;
			if(width_offset >= large_image->image_width)
			{
				width_offset = 0;
				x_offset = x;
				height_offset += large_image->images[i].c2d.tex->height;
				y_offset += draw_height;
			}
		}
	}
}

void Draw_line(float x_0, float y_0, uint32_t abgr8888_0, float x_1, float y_1, uint32_t abgr8888_1, float width)
{
	if(!util_draw_init)
		return;

	C2D_DrawLine(x_0, y_0, abgr8888_0, x_1, y_1, abgr8888_1, width, 0);
}

void Draw_frame_ready(void)
{
	if(!util_draw_init)
		return;

	C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
}

void Draw_screen_ready(Draw_screen screen, uint32_t abgr8888)
{
	if(!util_draw_init)
		return;

	if (screen <= DRAW_SCREEN_INVALID || screen >= DRAW_SCREEN_MAX)
		return;

	util_draw_current_screen = screen;
	C2D_TargetClear(util_draw_screen[screen], abgr8888);
	C2D_SceneBegin(util_draw_screen[screen]);
}

void Draw_apply_draw(void)
{
	if(!util_draw_init)
		return;

	C3D_FrameEnd(0);
	osTickCounterUpdate(&util_draw_frame_time_stopwatch);
	util_draw_frametime = osTickCounterRead(&util_draw_frame_time_stopwatch);

	util_draw_rendered_frames_cache++;
	if(osGetTime() >= util_draw_reset_fps_counter_time)
	{
		util_draw_rendered_frames = util_draw_rendered_frames_cache;
		util_draw_rendered_frames_cache = 0;
		util_draw_reset_fps_counter_time = osGetTime() + 1000;
	}
}

static inline uint32_t Draw_convert_to_pos(uint32_t height, uint32_t width, uint32_t img_height, uint32_t img_width, uint8_t pixel_size)
{
	(void)img_height;
	return (((img_width * height) + width) * pixel_size);
}

static uint32_t Draw_get_min_texture_size(uint32_t width_or_height)
{
	uint32_t texture_size = DEF_DRAW_MIN_TEXTURE_SIZE;

	while(texture_size < DEF_DRAW_MAX_TEXTURE_SIZE)
	{
		if(width_or_height <= texture_size)
			return texture_size;

		texture_size *= 2;
	}

	return DEF_DRAW_MAX_TEXTURE_SIZE;
}

static bool Draw_apply_crop(Tex3DS_SubTexture* sub_texture, float texture_width, float texture_height, float x_start, float x_end, float y_start, float y_end)
{
	bool is_rotated = Tex3DS_SubTextureRotated(sub_texture);

	//Check for args.
	if(x_start <= 0)
		x_start = 0;
	if(y_start <= 0)
		y_start = 0;
	if(is_rotated)
	{
		if(x_end >= texture_height)
			x_end = texture_height;
		if(y_end >= texture_width)
			y_end = texture_width;
	}
	else
	{
		if(x_end >= texture_width)
			x_end = texture_width;
		if(y_end >= texture_height)
			y_end = texture_height;
	}

	if(x_start >= x_end || y_start >= y_end)
		return false;

	//Crop it.
	if(is_rotated)
	{
		if(x_end < texture_height || x_start > 0)
		{
			if(x_end < texture_height)
				sub_texture->left = (1 - (x_end / texture_height));
			if(x_start > 0)
				sub_texture->right = (1 - (x_start / texture_height));

			sub_texture->width = (x_end - x_start);
		}
		if(y_end < texture_width || y_start > 0)
		{
			if(y_end < texture_width)
				sub_texture->bottom = (y_end / texture_width);
			if(y_start > 0)
				sub_texture->top = (y_start / texture_width);

			sub_texture->height = (y_end - y_start);
		}
	}
	else
	{
		if(x_end < texture_width || x_start > 0)
		{
			if(x_end < texture_width)
				sub_texture->right = (x_end / texture_width);
			if(x_start > 0)
				sub_texture->left = (x_start / texture_width);

			sub_texture->width = (x_end - x_start);
		}
		if(y_end < texture_height || y_start > 0)
		{
			if(y_end < texture_height)
				sub_texture->bottom = (1 - (y_end / texture_height));
			if(y_start > 0)
				sub_texture->top = (1 - (y_start / texture_height));

			sub_texture->height = (y_end - y_start);
		}
	}

	return true;
}

static void Draw_internal(const char* text, float x, float y, float base_size, float x_scale, float y_scale, float x_space_scale,
float y_space_scale, uint32_t abgr8888, Draw_text_align_x x_align, Draw_text_align_y y_align, float box_size_x,
float box_size_y, Draw_background texture_position, void* background_image, uint32_t texture_abgr8888)
{
	uint32_t line_count = 0;
	uint32_t array_count = 0;
	uint32_t length = 0;
	float width = 0, height = 0, original_x = 0, original_y = 0;
	float x_valid_min = 0, x_valid_max = 0, y_valid_min = 0, y_valid_max = 0;
	float* x_start = NULL;
	Exfont_one_char* part_text = NULL;
	original_x = x;
	original_y = y;

	if(!util_draw_init)
		return;

	if(!text || x_align <= DRAW_X_ALIGN_INVALID || x_align >= DRAW_X_ALIGN_MAX || y_align <= DRAW_Y_ALIGN_INVALID || y_align >= DRAW_Y_ALIGN_MAX
	|| texture_position <= DRAW_BACKGROUND_INVALID || texture_position >= DRAW_BACKGROUND_MAX)
		return;

	length = strlen(text);
	if(length == 0)
		return;

	//Allocate memory.
	length++;//For NULL terminator.
	part_text = (Exfont_one_char*)malloc(sizeof(Exfont_one_char) * length);
	x_start = (float*)malloc(sizeof(float) * length);
	if(!part_text || !x_start)
	{
		free(part_text);
		free(x_start);
		part_text = NULL;
		x_start = NULL;
		return;
	}

	//Set default valid range.
	x_valid_max = LCD_WIDTH(util_draw_current_screen);
	y_valid_max = LCD_HEIGHT;

	Exfont_text_parse(text, part_text, (length - 1), &array_count);

	//Calculate drawing position.
	if(x_align == DRAW_X_ALIGN_LEFT && y_align == DRAW_Y_ALIGN_TOP && texture_position == DRAW_BACKGROUND_NONE)
		x = original_x;
	else
	{
		uint32_t lines = 0;
		float x_min = 0, y_offset = 0, used_x = 0, used_x_max = 0, used_y_max = 0;
		Draw_image_data* image_data_pointer = NULL;

		for (uint32_t i = 0; i < array_count; i++)
		{
			if (part_text[i].buffer[0] == 0x0)
				break;//EOF.
			else if (part_text[i].buffer[0] == 0xA)
			{
				//New line.
				height = ((base_size * y_scale) + (base_size * y_space_scale));
				if(height > used_y_max)
					used_y_max = height;

				y_offset += used_y_max;
				if(x_align == DRAW_X_ALIGN_CENTER)
					x_start[lines] = (((box_size_x - used_x) / 2) + x);
				else if(x_align == DRAW_X_ALIGN_RIGHT)
					x_start[lines] = ((box_size_x - used_x) + x);

				used_y_max = 0;
				used_x = 0;
				lines++;
				continue;
			}

			Exfont_draw_get_text_size(&part_text[i], base_size, x_scale, y_scale, &width, &height);
			used_x += (width + (base_size * x_space_scale));
			height += (base_size * y_space_scale);
			if(used_x > used_x_max)
				used_x_max = used_x;
			if(height > used_y_max)
				used_y_max = height;
		}
		used_y_max = (y_offset + used_y_max);

		if(x_align == DRAW_X_ALIGN_CENTER)
			x_start[lines] = (((box_size_x - used_x) / 2.0f) + x);
		else if(x_align == DRAW_X_ALIGN_RIGHT)
			x_start[lines] = ((box_size_x - used_x) + x);
		if(y_align == DRAW_Y_ALIGN_CENTER)
			y = (((box_size_y - used_y_max) / 2.0f) + y);
		else if(y_align == DRAW_Y_ALIGN_BOTTOM)
			y = ((box_size_y - used_y_max) + y);

		lines++;

		if(x_align == DRAW_X_ALIGN_LEFT)
		{
			x = original_x;
			x_min = original_x;
		}
		else if(x_align == DRAW_X_ALIGN_CENTER || x_align == DRAW_X_ALIGN_RIGHT)
		{
			x = x_start[line_count];
			x_min = x_start[0];
			for (uint32_t i = 1; i < lines; i++)
			{
				if(x_min > x_start[i])
					x_min = x_start[i];
			}
		}

		image_data_pointer = (Draw_image_data*)background_image;
		if(texture_position == DRAW_BACKGROUND_ENTIRE_BOX || texture_position == DRAW_BACKGROUND_ENTIRE_BOX_CROP)
		{
			Draw_texture(image_data_pointer, texture_abgr8888, original_x, original_y, box_size_x, box_size_y);
			if(texture_position == DRAW_BACKGROUND_ENTIRE_BOX_CROP)
			{
				x_valid_min = original_x;
				x_valid_max = (original_x + box_size_x);
				y_valid_min = original_y;
				y_valid_max = (original_y + box_size_y);
			}
		}
		else if(texture_position == DRAW_BACKGROUND_UNDER_TEXT)
			Draw_texture(image_data_pointer, texture_abgr8888, x_min, y, used_x_max, used_y_max);
	}

	//Clamp to LCD resolution.
	x_valid_min = Util_max_d(x_valid_min, 0);
	y_valid_min = Util_max_d(y_valid_min, 0);
	x_valid_max = Util_min_d(x_valid_max, LCD_WIDTH(util_draw_current_screen));
	y_valid_max = Util_min_d(y_valid_max, LCD_HEIGHT);

	//Draw it.
	for (uint32_t i = 0; i < array_count; i++)
	{
		if (part_text[i].buffer[0] == 0x0)
			break;//EOF.
		else if (part_text[i].buffer[0] == 0xA)
		{
			//New line.
			y += ((base_size * y_scale) + (base_size * y_space_scale));
			if(x_align == DRAW_X_ALIGN_LEFT)
				x = original_x;
			else if(x_align == DRAW_X_ALIGN_CENTER || x_align == DRAW_X_ALIGN_RIGHT)
			{
				line_count++;
				x = x_start[line_count];
			}
			else
				x = original_x;

			continue;
		}

		Exfont_draw_external_fonts(&part_text[i], x, y, x_valid_min, x_valid_max, y_valid_min, y_valid_max, base_size, x_scale, y_scale, abgr8888, &width, &height);
		x += (width + (base_size * x_space_scale));
	}

	free(part_text);
	free(x_start);
	part_text = NULL;
	x_start = NULL;
}

static void Draw_texture_internal(C2D_Image image, uint32_t abgr8888, float x, float y, float x_size, float y_size, float angle, float center_x, float center_y)
{
	C2D_ImageTint tint = { 0, };
	C2D_DrawParams c2d_parameter =
	{
		{
			x,
			y,
			x_size,
			y_size
		},
		{
			center_x,
			center_y
		},
		0.0f,
		angle
	};

	if(!util_draw_init)
		return;

	if(!image.tex || !image.subtex || x_size <= 0 || y_size <= 0)
		return;

	if((x + x_size) < 0 || x > LCD_WIDTH(util_draw_current_screen) || (y + y_size) < 0 || y > LCD_HEIGHT)
		return;//Completely out of range, draw nothing.

	if(abgr8888 == DEF_DRAW_NO_COLOR)
		C2D_DrawImage(image, &c2d_parameter, NULL);
	else
	{
		C2D_PlainImageTint(&tint, abgr8888, 1);
		C2D_DrawImage(image, &c2d_parameter, &tint);
	}
}
