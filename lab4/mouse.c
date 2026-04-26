#include <lcom/lcf.h>
#include <stdint.h>
#include "mouse.h"

// ============================================================================
// VARIÁVEIS GLOBAIS
// ============================================================================
int mouse_hook_id = MOUSE_IRQ; // Guarda a linha de interrupção (12)
uint8_t mouse_byte;            // A gaveta onde o Interrupt Handler deixa o byte

// ============================================================================
// SUBSCRIÇÃO DAS INTERRUPÇÕES
// ============================================================================
int (mouse_subscribe_int)(uint8_t *bit_no) {
    if (bit_no == NULL) return 1;
    
    *bit_no = mouse_hook_id;
    
    // ATENÇÃO: IRQ_EXCLUSIVE é OBRIGATÓRIO para o rato no Minix, 
    // caso contrário o IH nativo do Minix rouba-nos os bytes todos!
    if (sys_irqsetpolicy(MOUSE_IRQ, IRQ_REENABLE | IRQ_EXCLUSIVE, &mouse_hook_id) != 0) {
        return 1;
    }
    return 0;
}

int (mouse_unsubscribe_int)() {
    if (sys_irqrmpolicy(&mouse_hook_id) != 0) {
        return 1;
    }
    return 0;
}

// ============================================================================
// INTERRUPT HANDLER (Lê apenas 1 byte do KBC)
// ============================================================================
void (mouse_ih)() {
    uint8_t status;

    // 1. Lê o Status Register (porta 0x64)
    if (util_sys_inb(KBC_STATUS_REG, &status) != 0) return;

    // 2. Verifica se o Output Buffer tem dados (Bit 0) 
    //    E se os dados vieram do Rato (Bit 5 - Aux Device)
    if ((status & BIT(0)) && (status & BIT(5))) {
        
        // 3. Verifica se não há erros de Paridade (Bit 7) ou Timeout (Bit 6)
        if ((status & (BIT(7) | BIT(6))) == 0) { 
            
            // 4. Lê o byte validado da porta 0x60 e guarda na global
            util_sys_inb(KBC_OUT_BUF, &mouse_byte);
        }
    }
}

// ============================================================================
// ENVIAR COMANDOS AO RATO (Com verificação de ACK e Polling)
// ============================================================================
int (mouse_write_cmd)(uint8_t cmd) {
    uint8_t status, ack_byte;
    int retries = 5; // Se o rato não perceber (NACK), tentamos até 5 vezes

    while (retries > 0) {
        
        // PASSO 1: Avisar o KBC que o próximo comando é para o Rato (0xD4)
        bool can_write = false;
        for (int i = 0; i < 5; i++) {
            if (util_sys_inb(KBC_STATUS_REG, &status) == 0 && (status & BIT(1)) == 0) { 
                sys_outb(KBC_CMD_REG, KBC_WRITE_TO_MOUSE); // 0xD4 para 0x64
                can_write = true;
                break;
            }
            tickdelay(micros_to_ticks(20000));
        }
        if (!can_write) return 1;

        // PASSO 2: Enviar o comando (ex: 0xF4) diretamente para o rato
        can_write = false;
        for (int i = 0; i < 5; i++) {
            if (util_sys_inb(KBC_STATUS_REG, &status) == 0 && (status & BIT(1)) == 0) {
                sys_outb(KBC_IN_BUF, cmd); // cmd para 0x60
                can_write = true;
                break;
            }
            tickdelay(micros_to_ticks(20000));
        }
        if (!can_write) return 1;

        // PASSO 3: Ler o Acknowledge Byte (Resposta do rato)
        bool can_read = false;
        for (int i = 0; i < 5; i++) {
            if (util_sys_inb(KBC_STATUS_REG, &status) == 0 && (status & BIT(0)) != 0) { 
                util_sys_inb(KBC_OUT_BUF, &ack_byte); // Lê a resposta da 0x60
                can_read = true;
                break;
            }
            tickdelay(micros_to_ticks(20000));
        }
        if (!can_read) return 1;

        // PASSO 4: Avaliar a resposta do rato e agir em conformidade
        if (ack_byte == MOUSE_ACK) {          // 0xFA -> Sucesso
            return 0; 
        } 
        else if (ack_byte == MOUSE_NACK) {    // 0xFE -> Erro de comunicação, repetir
            retries--;
        } 
        else if (ack_byte == MOUSE_ERR) {     // 0xFC -> Erro fatal, abortar
            return 1;
        }
    }
    
    return 1; // Esgotou as tentativas e não conseguiu
}
