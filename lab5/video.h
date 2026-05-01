#ifndef _VIDEOH
#define _VIDEOH

#include <lcom/lcf.h>
#include <stdint.h>

// ============================================================================
// MACROS: VBE e Video Card
// ============================================================================

// Interrupção BIOS para serviços de vídeo
#define BIOS_VIDEO_INT      0x10

// Funções VBE
#define VBE_AH              0x4F   // Identificador de chamada VBE (obrigatório em AH)
#define VBE_SET_MODE        0x02   // AL: Set VBE Mode
#define VBE_GET_MODE_INFO   0x01   // AL: Return VBE Mode Info
#define VBE_GET_CTRL_INFO   0x00   // AL: Return VBE Controller Info

// Função BIOS standard (não VBE) para voltar ao modo de texto
#define BIOS_SET_MODE       0x00   // AH = 0x00 -> Set Video Mode
#define BIOS_TEXT_MODE      0x03   // AL = 0x03 -> modo texto 80x25

// Flags do registo BX para Set VBE Mode
#define VBE_LINEAR_FB       BIT(14) // Bit 14: usar Linear Frame Buffer
// Bit 15 deve estar a 0 para limpar a memória de vídeo ao mudar de modo

// VBE Modes disponíveis
#define VBE_MODE_0x105      0x105   // 1024x768, Indexed, 8bpp
#define VBE_MODE_0x110      0x110   // 640x480,  Direct, 15bpp (1:5:5:5)
#define VBE_MODE_0x115      0x115   // 800x600,  Direct, 24bpp (8:8:8)
#define VBE_MODE_0x11A      0x11A   // 1280x1024, Direct, 16bpp (5:6:5)
#define VBE_MODE_0x14C      0x14C   // 1152x864,  Direct, 32bpp (8:8:8:8)


int vg_set_mode(uint16_t mode);

// CORRIGIDO: char -> char* (retorna um ponteiro)
char *vg_get_video_mem(void);

uint16_t vg_get_hres(void);

uint16_t vg_get_vres(void);

unsigned vg_get_bytes_per_pixel(void);

int vg_draw_pixel(uint16_t x, uint16_t y, uint32_t color);

int vg_draw_pixmap(uint8_t *pixmap, xpm_image_t img, uint16_t x, uint16_t y);

#endif /* _VIDEOH */
