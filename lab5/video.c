// IMPORTANT: you must include the following line in all your C files
#include <lcom/lcf.h>

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "video.h"

// ============================================================================
// VARIÁVEIS GLOBAIS ESTÁTICAS
// (limitadas a este ficheiro — equivalente ao "objeto" de vídeo)
// ============================================================================

static char *video_mem;           // Endereço virtual onde a VRAM está mapeada
static vbe_mode_info_t vmi;       // Informações do modo VBE ativo
static unsigned bytes_per_pixel;  // Número de bytes por pixel no modo atual

// ============================================================================
// GETTERS (para acesso externo sem expor as variáveis globais)
// ============================================================================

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

// ============================================================================
// INICIALIZAÇÃO DO MODO GRÁFICO VBE
// ============================================================================

int vg_set_mode(uint16_t mode) {
    // PASSO 1: Obter informações do modo VBE (endereço físico da VRAM, resolução, etc.)
    if (vbe_get_mode_info(mode, &vmi) != 0) {
        printf("vg_set_mode: vbe_get_mode_info() failed for mode 0x%03X\n", mode);
        return 1;
    }

    // PASSO 2: Calcular o número de bytes por pixel
    // BitsPerPixel pode ser 8, 15, 16, 24 ou 32 — arredondar para cima em bytes
    bytes_per_pixel = (vmi.BitsPerPixel + 7) / 8;

    // PASSO 3: Calcular o tamanho total da VRAM a mapear (resolução × bytes/pixel)
    unsigned int vram_base = vmi.PhysBasePtr;
    unsigned int vram_size = vmi.XResolution * vmi.YResolution * bytes_per_pixel;

    // PASSO 4: Dar permissão ao processo para mapear este intervalo de memória física
    struct minix_mem_range mr;
    mr.mr_base  = (phys_bytes) vram_base;
    mr.mr_limit = mr.mr_base + vram_size;

    int r;
    if (OK != (r = sys_privctl(SELF, SYS_PRIV_ADD_MEM, &mr))) {
        panic("vg_set_mode: sys_privctl (ADD_MEM) failed: %d\n", r);
        return 1;
    }

    // PASSO 5: Mapear a memória física da VRAM no espaço de endereçamento do processo
    video_mem = vm_map_phys(SELF, (void *) mr.mr_base, vram_size);
    if (video_mem == MAP_FAILED) {
        panic("vg_set_mode: vm_map_phys() failed\n");
        return 1;
    }

    // PASSO 6: Invocar a função VBE 0x02 (Set VBE Mode) via interrupção BIOS 0x10
    reg86_t reg;
    memset(&reg, 0, sizeof(reg));   // Bit 15 de BX fica a 0 -> limpa a memória de vídeo

    reg.intno = BIOS_VIDEO_INT;     // INT 0x10
    reg.ah    = VBE_AH;             // 0x4F — identificador de chamada VBE
    reg.al    = VBE_SET_MODE;       // 0x02 — função "Set VBE Mode"

    // BX: modo desejado + bit 14 para ativar o Linear Frame Buffer
    reg.bx    = mode | VBE_LINEAR_FB;

    if (sys_int86(&reg) != OK) {
        printf("vg_set_mode: sys_int86() failed\n");
        return 1;
    }

    // Verificar se a chamada VBE foi bem-sucedida (AH deve ser 0x00 e AL 0x4F)
    if (reg.ah != 0x00) {
        printf("vg_set_mode: VBE Set Mode returned error (AH=0x%02X)\n", reg.ah);
        return 1;
    }

    return 0;
}

// ============================================================================
// DESENHO DE PIXELS
// ============================================================================

int vg_draw_pixel(uint16_t x, uint16_t y, uint32_t color) {
    // Verificar limites do ecrã
    if (x >= vmi.XResolution || y >= vmi.YResolution)
        return 1;

    // Calcular o offset em bytes na VRAM:
    //   offset = (y * largura_ecrã + x) * bytes_por_pixel
    char *pixel = video_mem + (y * vmi.XResolution + x) * bytes_per_pixel;

    // Copiar apenas os bytes necessários da cor (menos significativos primeiro)
    // Funciona para 1, 2, 3 e 4 bytes por pixel
    for (unsigned i = 0; i < bytes_per_pixel; i++) {
        pixel[i] = (color >> (8 * i)) & 0xFF;
    }

    return 0;
}

// NOTA: vg_draw_hline e vg_draw_rectangle NÃO são definidas aqui.
// O LCF já fornece as implementações de vg_draw_hline_() e vg_draw_rectangle_()
// em liblcf.a — elas fazem o tracing e chamam vg_draw_pixel() internamente.
// Redefinir essas funções causaria "multiple definition" no linker.

// ============================================================================
// DESENHO DE PIXMAPS (XPM)
// ============================================================================

int vg_draw_pixmap(uint8_t *pixmap, xpm_image_t img, uint16_t x, uint16_t y) {
    if (pixmap == NULL)
        return 1;

    // Iterar linha a linha e pixel a pixel sobre o pixmap
    for (uint16_t row = 0; row < img.height; row++) {
        for (uint16_t col = 0; col < img.width; col++) {

            // Offset dentro do pixmap: cada pixel ocupa bytes_per_pixel bytes
            uint8_t *src = pixmap + (row * img.width + col) * bytes_per_pixel;

            // Reconstruir o valor da cor a partir dos bytes do pixmap
            uint32_t color = 0;
            for (unsigned b = 0; b < bytes_per_pixel; b++) {
                color |= ((uint32_t) src[b]) << (8 * b);
            }

            // Desenhar o pixel na posição correta do ecrã
            if (vg_draw_pixel(x + col, y + row, color) != 0)
                return 1;
        }
    }

    return 0;
}
