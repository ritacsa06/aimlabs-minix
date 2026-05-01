// IMPORTANT: you must include the following line in all your C files
#include <lcom/lcf.h>

#include <lcom/lab5.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "video.h"
#include "kbc.h"

int main(int argc, char *argv[]) {
    // Define o idioma das mensagens do LCF
    lcf_set_language("EN-US");

    // Regista as chamadas de funções no ficheiro de trace
    lcf_trace_calls("/home/lcom/labs/lab5/trace.txt");

    // Guarda o output do printf num ficheiro
    lcf_log_output("/home/lcom/labs/lab5/output.txt");

    // Passa o controlo ao LCF (interpreta os argumentos e chama a função certa)
    if (lcf_start(argc, argv))
        return 1;

    // Limpeza final do LCF (deve ser sempre a última instrução antes do return)
    lcf_cleanup();

    return 0;
}

// ============================================================================
// TESTE 1: Mudar para modo gráfico e voltar ao modo de texto
// ============================================================================

int (video_test_init)(uint16_t mode, uint8_t delay) {

    // PASSO 1: Mapear a VRAM e mudar para o modo gráfico especificado
    // NOTA: o LCF exige que o mapeamento da VRAM (vbe_get_mode_info + vm_map_phys)
    // seja feito ANTES de invocar a função VBE Set Mode.
    // vg_set_mode() já trata desta ordem internamente.
    if (vg_set_mode(mode) != 0) {
        printf("video_test_init: vg_set_mode(0x%03X) failed\n", mode);
        return 1;
    }

    // PASSO 2: Aguardar o número de segundos indicado
    tickdelay(micros_to_ticks(delay * 1000000UL));

    // PASSO 3: Voltar ao modo de texto padrão do Minix
    if (vg_exit() != 0) {
        printf("video_test_init: vg_exit() failed\n");
        return 1;
    }

    return 0;
}

// ============================================================================
// TESTE 2: Mudar para modo gráfico e desenhar um retângulo
// ============================================================================

int (video_test_rectangle)(uint16_t mode, uint16_t x, uint16_t y,
                           uint16_t width, uint16_t height, uint32_t color) {
    uint8_t kbc_bit_no;
    uint32_t irq_set_kbc;
    int ipc_status;
    message msg;

    // PASSO 1: Mapear a VRAM e mudar para o modo gráfico
    // (o LCF exige mapeamento antes da mudança de modo — vg_set_mode trata disso)
    if (vg_set_mode(mode) != 0) {
        printf("video_test_rectangle: vg_set_mode(0x%03X) failed\n", mode);
        return 1;
    }

    // PASSO 2: Desenhar o retângulo na VRAM
    if (vg_draw_rectangle(x, y, width, height, color) != 0) {
        printf("video_test_rectangle: vg_draw_rectangle() failed\n");
        vg_exit();
        return 1;
    }

    // PASSO 3: Subscrever interrupções do teclado para detetar ESC
    if (kbc_subscribe_int(&kbc_bit_no) != 0) {
        printf("video_test_rectangle: kbc_subscribe_int() failed\n");
        vg_exit();
        return 1;
    }
    irq_set_kbc = BIT(kbc_bit_no);

    // PASSO 4: Aguardar pelo breakcode da tecla ESC (0x81) para terminar
    int done = 0;
    while (!done) {
        if (driver_receive(ANY, &msg, &ipc_status) != 0)
            continue;

        if (is_ipc_notify(ipc_status)) {
            switch (_ENDPOINT_P(msg.m_source)) {
                case HARDWARE:
                    if (msg.m_notify.interrupts & irq_set_kbc) {
                        kbc_ih();

                        if (kbc_get_ih_error())
                            break;

                        // ESC breakcode = 0x81 (1 byte)
                        if (kbc_get_scancode_byte() == ESC_BREAKCODE)
                            done = 1;
                    }
                    break;
                default:
                    break;
            }
        }
    }

    // PASSO 5: Cancelar subscrição e voltar ao modo de texto
    if (kbc_unsubscribe_int() != 0)
        return 1;

    if (vg_exit() != 0) {
        printf("video_test_rectangle: vg_exit() failed\n");
        return 1;
    }

    return 0;
}

// ============================================================================
// TESTE 3: Mudar para modo 0x105 e desenhar uma imagem XPM
// ============================================================================

int (video_test_xpm)(xpm_map_t xpm, uint16_t x, uint16_t y) {
    uint8_t kbc_bit_no;
    uint32_t irq_set_kbc;
    int ipc_status;
    message msg;

    // PASSO 1: Mapear a VRAM e mudar para o modo 0x105 (Indexed, 8bpp, 1024x768)
    // O enunciado especifica explicitamente o modo 0x105 para esta função
    if (vg_set_mode(VBE_MODE_0x105) != 0) {
        printf("video_test_xpm: vg_set_mode(0x105) failed\n");
        return 1;
    }

    // PASSO 2: Carregar o XPM e convertê-lo em pixmap
    // XPM_INDEXED porque o modo 0x105 usa o modelo de cor Indexed (8bpp)
    xpm_image_t img;
    uint8_t *pixmap = xpm_load(xpm, XPM_INDEXED, &img);
    if (pixmap == NULL) {
        printf("video_test_xpm: xpm_load() failed\n");
        vg_exit();
        return 1;
    }

    // PASSO 3: Desenhar o pixmap na posição (x, y)
    if (vg_draw_pixmap(pixmap, img, x, y) != 0) {
        printf("video_test_xpm: vg_draw_pixmap() failed\n");
        vg_exit();
        return 1;
    }

    // PASSO 4: Subscrever interrupções do teclado para detetar ESC
    if (kbc_subscribe_int(&kbc_bit_no) != 0) {
        printf("video_test_xpm: kbc_subscribe_int() failed\n");
        vg_exit();
        return 1;
    }
    irq_set_kbc = BIT(kbc_bit_no);

    // PASSO 5: Aguardar pelo breakcode da tecla ESC (0x81)
    int done = 0;
    while (!done) {
        if (driver_receive(ANY, &msg, &ipc_status) != 0)
            continue;

        if (is_ipc_notify(ipc_status)) {
            switch (_ENDPOINT_P(msg.m_source)) {
                case HARDWARE:
                    if (msg.m_notify.interrupts & irq_set_kbc) {
                        kbc_ih();

                        if (kbc_get_ih_error())
                            break;

                        if (kbc_get_scancode_byte() == ESC_BREAKCODE)
                            done = 1;
                    }
                    break;
                default:
                    break;
            }
        }
    }

    // PASSO 6: Cancelar subscrição e voltar ao modo de texto
    if (kbc_unsubscribe_int() != 0)
        return 1;

    if (vg_exit() != 0) {
        printf("video_test_xpm: vg_exit() failed\n");
        return 1;
    }

    return 0;
}
