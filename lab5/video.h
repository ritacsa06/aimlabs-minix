#ifndef _VIDEOH
#define _VIDEOH

#include <lcom/lcf.h>
#include <stdint.h>


#define BIOS_VIDEO_INT      0x10


#define VBE_AH              0x4F   
#define VBE_SET_MODE        0x02  
#define VBE_GET_MODE_INFO   0x01   
#define VBE_GET_CTRL_INFO   0x00  


#define BIOS_SET_MODE       0x00   
#define BIOS_TEXT_MODE      0x03   


#define VBE_LINEAR_FB       BIT(14)



#define VBE_MODE_0x105      0x105   
#define VBE_MODE_0x110      0x110   
#define VBE_MODE_0x115      0x115   
#define VBE_MODE_0x11A      0x11A   
#define VBE_MODE_0x14C      0x14C  


int vg_set_mode(uint16_t mode);


char *vg_get_video_mem(void);

uint16_t vg_get_hres(void);

uint16_t vg_get_vres(void);

unsigned vg_get_bytes_per_pixel(void);

int vg_draw_pixel(uint16_t x, uint16_t y, uint32_t color);

int vg_draw_pixmap(uint8_t *pixmap, xpm_image_t img, uint16_t x, uint16_t y);

/* ---- Game VBE mode ---- */
#define GAME_VBE_MODE  VBE_MODE_0x115

/* ---- Colours (0xRRGGBB) ---- */
#define COLOR_BG         0x0D1117u
#define COLOR_UI_BG      0x161B22u
#define COLOR_UI_BORDER  0x30363Du
#define COLOR_WHITE      0xFFFFFFu
#define COLOR_BLACK      0x000000u
#define COLOR_RED        0xFF4444u
#define COLOR_RED_DARK   0x880000u
#define COLOR_GREEN      0x00FF88u
#define COLOR_YELLOW     0xFFD700u
#define COLOR_ORANGE     0xFF8C00u
#define COLOR_CYAN       0x00CCFFu
#define COLOR_GRAY       0x888888u
#define COLOR_DARK_GRAY  0x444444u
#define COLOR_CROSSHAIR  0xFFFFFFu
#define COLOR_NEON_PINK 0xFF007Fu

/* ---- Double buffering ---- */
int  vg_init_double_buffer(void);
void vg_free_buffers(void);
void vg_swap_buffers(void);

/* ---- Drawing to back buffer ---- */
int  screen_draw_pixel(uint16_t x, uint16_t y, uint32_t color);
int  screen_draw_hline(uint16_t x, uint16_t y, uint16_t len, uint32_t color);
int  screen_draw_vline(uint16_t x, uint16_t y, uint16_t len, uint32_t color);
int  screen_draw_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color);
int  screen_draw_rect_outline(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color);
int  screen_fill(uint32_t color);

#endif /* _VIDEOH */
