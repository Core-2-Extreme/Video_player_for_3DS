#if !defined(DEF_CONVERTER_H)
#define DEF_CONVERTER_H
#include <stdbool.h>
#include <stdint.h>
#include "system/util/converter_types.h"

#if DEF_CONVERTER_SW_FFMPEG_COLOR_API_ENABLE

/**
 * @brief Convert color format and/or size.
 * @param parameters (in) Pointer for parameters.
 * @return On success DEF_SUCCESS, on failure DEF_ERR_*.
 * @note Thread safe.
*/
uint32_t Util_converter_convert_color(Converter_color_parameters* parameters);

#else

#define Util_converter_convert_color(...) DEF_ERR_DISABLED

#endif //DEF_CONVERTER_SW_FFMPEG_COLOR_API_ENABLE

#if DEF_CONVERTER_SW_FFMPEG_AUDIO_API_ENABLE

/**
 * @brief Convert audio format and/or sample rate.
 * @param parameters (in) Pointer for parameters.
 * @return On success DEF_SUCCESS, on failure DEF_ERR_*.
 * @note Thread safe.
*/
uint32_t Util_converter_convert_audio(Converter_audio_parameters* parameters);

#else

#define Util_converter_convert_audio(...) DEF_ERR_DISABLED

#endif //DEF_CONVERTER_SW_FFMPEG_AUDIO_API_ENABLE

#if DEF_CONVERTER_SW_API_ENABLE

/**
 * @brief Convert RAW_PIXEL_YUV420P to RAW_PIXEL_RGB565LE.
 * @param yuv420p (in) Pointer for RAW_PIXEL_YUV420P data.
 * @param rgb565le (out) Pointer for RAW_PIXEL_RGB565LE data, the pointer will be allocated inside of function.
 * @param width (in) Picture width.
 * @param height (in) Picture height.
 * @return On success DEF_SUCCESS, on failure DEF_ERR_*.
 * @note Thread safe.
*/
uint32_t Util_converter_yuv420p_to_rgb565le(const uint8_t* yuv420p, uint8_t** rgb565le, uint32_t width, uint32_t height);

/**
 * @brief Convert RAW_PIXEL_YUV420P to RAW_PIXEL_BGR888.
 * @param yuv420p (in) Pointer for RAW_PIXEL_YUV420P data.
 * @param bgr888 (out) Pointer for RAW_PIXEL_BGR888 data, the pointer will be allocated inside of function.
 * @param width (in) Picture width.
 * @param height (in) Picture height.
 * @return On success DEF_SUCCESS, on failure DEF_ERR_*.
 * @note Thread safe.
*/
uint32_t Util_converter_yuv420p_to_bgr888(const uint8_t* yuv420p, uint8_t** bgr888, uint32_t width, uint32_t height);

/**
 * @brief Convert RAW_PIXEL_RGBA8888 to RAW_PIXEL_ABGR8888.
 * @param rgba_abgr8888 (in/out) Pointer for RAW_PIXEL_RGBA8888/RAW_PIXEL_ABGR8888 data.
 * @param width (in) Picture width.
 * @param height (in) Picture height.
 * @return On success DEF_SUCCESS, on failure DEF_ERR_*.
 * @note Thread safe.
*/
uint32_t Util_converter_rgba8888_to_abgr8888(uint8_t* rgba_abgr8888, uint32_t width, uint32_t height);

/**
 * @brief Convert RAW_PIXEL_RGB888 to RAW_PIXEL_BGR888.
 * @param rgb_bgr888 (in/out) Pointer for RAW_PIXEL_RGB888/RAW_PIXEL_BGR888 data.
 * @param width (in) Picture width.
 * @param height (in) Picture height.
 * @return On success DEF_SUCCESS, on failure DEF_ERR_*.
 * @note Thread safe.
*/
uint32_t Util_converter_rgb888_to_bgr888(uint8_t* rgb_bgr888, uint32_t width, uint32_t height);

/**
 * @brief Rotate RAW_PIXEL_RGB888 90 degree.
 * @param rgb888 (in) Pointer for RAW_PIXEL_RGB888 data.
 * @param rotated_rgb888 (out) Pointer for rotated RAW_PIXEL_RGB888 data, the pointer will be allocated inside of function.
 * @param width (in) Picture width.
 * @param height (in) Picture height.
 * @param rotated_width (out) new (after rotated) picture width.
 * @param rotated_height (out) new (after rotated) picture height.
 * @return On success DEF_SUCCESS, on failure DEF_ERR_*.
 * @note Thread safe.
*/
uint32_t Util_converter_rgb888_rotate_90_degree(const uint8_t* rgb888, uint8_t** rotated_rgb888, uint32_t width, uint32_t height, uint32_t* rotated_width, uint32_t* rotated_height);

#else

#define Util_converter_yuv420p_to_rgb565le(...) DEF_ERR_DISABLED
#define Util_converter_yuv420p_to_bgr888(...) DEF_ERR_DISABLED
#define Util_converter_rgba8888_to_abgr8888(...) DEF_ERR_DISABLED
#define Util_converter_rgb888_to_bgr888(...) DEF_ERR_DISABLED
#define Util_converter_rgb888_rotate_90_degree(...) DEF_ERR_DISABLED

#endif //DEF_CONVERTER_SW_API_ENABLE

#if DEF_CONVERTER_SW_ASM_API_ENABLE

/**
 * @brief Convert RAW_PIXEL_YUV420P to RAW_PIXEL_RGB565LE (assembly optimized).
 * @param yuv420p (in) Pointer for RAW_PIXEL_YUV420P data.
 * @param rgb565le (out) Pointer for RAW_PIXEL_RGB565LE data, the pointer will be allocated inside of function.
 * @param width (in) Picture width.
 * @param height (in) Picture height.
 * @return On success DEF_SUCCESS, on failure DEF_ERR_*.
 * @note Thread safe.
*/
uint32_t Util_converter_yuv420p_to_rgb565le_asm(const uint8_t* yuv420p, uint8_t** rgb565le, uint32_t width, uint32_t height);

/**
 * @brief Convert RAW_PIXEL_YUV420P to RAW_PIXEL_BGR888 (assembly optimized).
 * @param yuv420p (in) Pointer for RAW_PIXEL_YUV420P data.
 * @param bgr888 (out) Pointer for RAW_PIXEL_BGR888 data, the pointer will be allocated inside of function.
 * @param width (in) Picture width.
 * @param height (in) Picture height.
 * @return On success DEF_SUCCESS, on failure DEF_ERR_*.
 * @note Thread safe.
*/
uint32_t Util_converter_yuv420p_to_bgr888_asm(const uint8_t* yuv420p, uint8_t** bgr888, uint32_t width, uint32_t height);

#else

#define Util_converter_yuv420p_to_rgb565le_asm(...) DEF_ERR_DISABLED
#define Util_converter_yuv420p_to_bgr888_asm(...) DEF_ERR_DISABLED

#endif //DEF_CONVERTER_SW_ASM_API_ENABLE

#if DEF_CONVERTER_HW_API_ENABLE

/**
 * @brief Initialize a y2r(hardware color converter).
 * @return On success DEF_SUCCESS, on failure DEF_ERR_* or Nintendo API's error.
 * @warning Thread dangerous (untested).
*/
uint32_t Util_converter_y2r_init(void);

/**
 * @brief Convert RAW_PIXEL_YUV420P to RAW_PIXEL_RGB565LE (hardware conversion).
 * @param yuv420p (in) Pointer for RAW_PIXEL_YUV420P data.
 * @param rgb565le (out) Pointer for RAW_PIXEL_RGB565LE data, the pointer will be allocated inside of function.
 * @param width (in) Picture width.
 * @param height (in) Picture height.
 * @param texture_format (in) When true, RAW_PIXEL_RGB565LE data will be outputted as texture format that
 * can be used for Draw_texture_set_data_direct().
 * @return On success DEF_SUCCESS, on failure DEF_ERR_* or Nintendo API's error.
 * @warning Thread dangerous (untested).
*/
uint32_t Util_converter_y2r_yuv420p_to_rgb565le(const uint8_t* yuv420p, uint8_t** rgb565le, uint16_t width, uint16_t height, bool is_texture_format);

/**
 * @brief Convert RAW_PIXEL_YUV420P to RAW_PIXEL_BGR888 (hardware conversion).
 * @param yuv420p (in) Pointer for RAW_PIXEL_YUV420P data.
 * @param bgr888 (out) Pointer for RAW_PIXEL_BGR888 data, the pointer will be allocated inside of function.
 * @param width (in) Picture width.
 * @param height (in) Picture height.
 * @param texture_format (in) When true, RAW_PIXEL_BGR888 data will be outputted as texture format that
 * can be used for Draw_texture_set_data_direct().
 * @return On success DEF_SUCCESS, on failure DEF_ERR_* or Nintendo API's error.
 * @warning Thread dangerous (untested).
*/
uint32_t Util_converter_y2r_yuv420p_to_bgr888(const uint8_t* yuv420p, uint8_t** bgr888, uint16_t width, uint16_t height, bool is_texture_format);

/**
 * @brief Uninitialize a y2r(hardware color converter).
 * Do nothing if y2r API is not initialized.
 * @warning Thread dangerous (untested).
*/
void Util_converter_y2r_exit(void);

#else

#define Util_converter_y2r_init() DEF_ERR_DISABLED
#define Util_converter_y2r_yuv420p_to_rgb565le(...) DEF_ERR_DISABLED
#define Util_converter_y2r_yuv420p_to_bgr888(...) DEF_ERR_DISABLED
#define Util_converter_y2r_exit()

#endif //DEF_CONVERTER_HW_API_ENABLE

#endif //!defined(DEF_CONVERTER_H)
