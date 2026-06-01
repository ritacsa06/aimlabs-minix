// IMPORTANT: you must include the following line in all your C files
#include <lcom/lcf.h>

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "video.h"


static char *video_mem;
static char *back_buffer = NULL;
static vbe_mode_info_t vmi;
static unsigned bytes_per_pixel;

static char *active_buf(void) {
    return back_buffer ? back_buffer : video_mem;
}  


char *vg_get_video_mem(void) {
    return video_mem;
}

uint16_t vg_get_hres(void) {
    return vmi.XResolution;
}

uint16_t vg_get_vres(void) {
    return vmi.YResolution;
}

unsigned vg_get_bytes_per_pixel(void) {
    return bytes_per_pixel;
}


int vg_set_mode(uint16_t mode) {

    if (vbe_get_mode_info(mode, &vmi) != 0) {
        printf("vg_set_mode: vbe_get_mode_info() failed for mode 0x%03X\n", mode);
        return 1;
    }

    
    bytes_per_pixel = (vmi.BitsPerPixel + 7) / 8;

    
    unsigned int vram_base = vmi.PhysBasePtr;
    unsigned int vram_size = vmi.XResolution * vmi.YResolution * bytes_per_pixel;

    
    struct minix_mem_range mr;
    mr.mr_base  = (phys_bytes) vram_base;
    mr.mr_limit = mr.mr_base + vram_size;

    int r;
    if (OK != (r = sys_privctl(SELF, SYS_PRIV_ADD_MEM, &mr))) {
        panic("vg_set_mode: sys_privctl (ADD_MEM) failed: %d\n", r);
        return 1;
    }

    video_mem = vm_map_phys(SELF, (void *) mr.mr_base, vram_size);
    if (video_mem == MAP_FAILED) {
        panic("vg_set_mode: vm_map_phys() failed\n");
        return 1;
    }


    reg86_t reg;
    memset(&reg, 0, sizeof(reg));   

    reg.intno = BIOS_VIDEO_INT;    
    reg.ah    = VBE_AH;            
    reg.al    = VBE_SET_MODE;       

    reg.bx    = mode | VBE_LINEAR_FB;

    if (sys_int86(&reg) != OK) {
        printf("vg_set_mode: sys_int86() failed\n");
        return 1;
    }

    
    if (reg.ah != 0x00) {
        printf("vg_set_mode: VBE Set Mode returned error (AH=0x%02X)\n", reg.ah);
        return 1;
    }

    return 0;
}


int vg_draw_pixel(uint16_t x, uint16_t y, uint32_t color) {
    
    if (x >= vmi.XResolution || y >= vmi.YResolution)
        return 1;

    
    char *pixel = video_mem + (y * vmi.XResolution + x) * bytes_per_pixel;

    
    for (unsigned i = 0; i < bytes_per_pixel; i++) {
        pixel[i] = (color >> (8 * i)) & 0xFF;
    }

    return 0;
}


/* ---- Double buffer ---- */

int vg_init_double_buffer(void) {
    size_t sz = (size_t)vmi.XResolution * vmi.YResolution * bytes_per_pixel;
    back_buffer = malloc(sz);
    if (!back_buffer) return 1;
    memset(back_buffer, 0, sz);
    return 0;
}

void vg_free_buffers(void) {
    if (back_buffer) { free(back_buffer); back_buffer = NULL; }
}

void vg_swap_buffers(void) {
    if (!back_buffer) return;
    memcpy(video_mem, back_buffer,
           (size_t)vmi.XResolution * vmi.YResolution * bytes_per_pixel);
}

/* ---- Drawing functions (write to back buffer) ---- */

int screen_draw_pixel(uint16_t x, uint16_t y, uint32_t color) {
    if (x >= vmi.XResolution || y >= vmi.YResolution) return 1;
    char *p = active_buf() + ((size_t)y * vmi.XResolution + x) * bytes_per_pixel;
    for (unsigned b = 0; b < bytes_per_pixel; b++)
        p[b] = (char)((color >> (8 * b)) & 0xFF);
    return 0;
}

int screen_draw_hline(uint16_t x, uint16_t y, uint16_t len, uint32_t color) {
    if (y >= vmi.YResolution || x >= vmi.XResolution) return 1;
    uint16_t end = (x + len <= vmi.XResolution) ? (uint16_t)(x + len) : vmi.XResolution;
    char *row = active_buf() + ((size_t)y * vmi.XResolution + x) * bytes_per_pixel;
    for (uint16_t col = x; col < end; col++)
        for (unsigned b = 0; b < bytes_per_pixel; b++)
            *row++ = (char)((color >> (8 * b)) & 0xFF);
    return 0;
}

int screen_draw_vline(uint16_t x, uint16_t y, uint16_t len, uint32_t color) {
    for (uint16_t r = y; r < y + len && r < vmi.YResolution; r++)
        screen_draw_pixel(x, r, color);
    return 0;
}

int screen_draw_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color) {
    uint16_t y_end = (y + h <= vmi.YResolution) ? (uint16_t)(y + h) : vmi.YResolution;
    for (uint16_t r = y; r < y_end; r++)
        screen_draw_hline(x, r, w, color);
    return 0;
}

int screen_draw_rect_outline(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color) {
    screen_draw_hline(x, y,                   w, color);
    screen_draw_hline(x, (uint16_t)(y+h-1),   w, color);
    screen_draw_vline(x,               y, h, color);
    screen_draw_vline((uint16_t)(x+w-1), y, h, color);
    return 0;
}

int screen_fill(uint32_t color) {
    return screen_draw_rect(0, 0, vmi.XResolution, vmi.YResolution, color);
}

/* ---- Pixmap ---- */

int vg_draw_pixmap(uint8_t *pixmap, xpm_image_t img, uint16_t x, uint16_t y) {
    if (pixmap == NULL)
        return 1;

    
    for (uint16_t row = 0; row < img.height; row++) {
        for (uint16_t col = 0; col < img.width; col++) {

            
            uint8_t *src = pixmap + (row * img.width + col) * bytes_per_pixel;

           
            uint32_t color = 0;
            for (unsigned b = 0; b < bytes_per_pixel; b++) {
                color |= ((uint32_t) src[b]) << (8 * b);
            }

            
            if (vg_draw_pixel(x + col, y + row, color) != 0)
                return 1;
        }
    }

    return 0;
}
