#pragma once
#include "plat.h"
#define APP_NAME "MirthMancer"
#define APP_SPLASH_RGB RGB(166, 133, 248)
#define APP_BLOCK 256u
#define APP_CANVAS_PX (240u * 120u)
enum { OBJ_PANEL, OBJ_NOBJ };
#define APP_STORE_MAP {0xDC000u}
#define APP_FILES
#define APP_FILE_READ_BUSY
#define APP_HOST_EXPECT
int app_file(uint32_t i, plat_file_info_t *f);
int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n);
int app_file_begin(uint32_t i, uint32_t n);
int app_file_write(uint32_t i, uint32_t off, const uint8_t *src, uint32_t n);
int app_file_commit(uint32_t i, uint32_t n, uint32_t crc);
int app_file_delete(uint32_t i);
int app_file_busy(void);
void app_file_changed(uint32_t obj);
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
int app_expect(const char *what, int *got);
