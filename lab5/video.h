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

#endif /* _VIDEOH */
