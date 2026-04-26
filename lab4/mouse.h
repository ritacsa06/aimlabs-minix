#ifndef _LCOM_MOUSE_H_
#define _LCOM_MOUSE_H_

#include <lcom/lcf.h>
#include <stdint.h>

// ============================================================================
// MACROS: Controlador i8042 (KBC) e Rato PS/2
// ============================================================================

#define MOUSE_IRQ           12    // Linha de Interrupção do Rato (IRQ 12)

// Portas de I/O do i8042
#define KBC_CMD_REG         0x64  // Porta para enviar comandos para o KBC
#define KBC_STATUS_REG      0x64  // Porta para ler o estado do KBC
#define KBC_OUT_BUF         0x60  // Porta para ler dados do rato (Output Buffer)
#define KBC_IN_BUF          0x60  // Porta para enviar argumentos/comandos (Input Buffer)

// Comandos de Interação KBC <-> Rato
#define KBC_WRITE_TO_MOUSE  0xD4  // KBC: "O próximo byte é para o Aux Device (Rato)"

// Comandos do Rato
#define MOUSE_ENABLE_DATA   0xF4  // Activa envio de pacotes (Stream Mode)
#define MOUSE_DISABLE_DATA  0xF5  // Desactiva envio de pacotes

// Respostas do Rato (Acknowledge Bytes)
#define MOUSE_ACK           0xFA  // Tudo OK
#define MOUSE_NACK          0xFE  // Erro leve (Repetir comando)
#define MOUSE_ERR           0xFC  // Erro fatal (Abortar)

// ============================================================================
// PROTÓTIPOS DAS FUNÇÕES
// ============================================================================

/**
 * @brief Subscreve as interrupções do rato.
 * @param bit_no Apontador para a variável onde será guardada a máscara (hook_id)
 * @return 0 em caso de sucesso, 1 em caso de erro
 */
int (mouse_subscribe_int)(uint8_t *bit_no);

/**
 * @brief Cancela a subscrição das interrupções do rato.
 * @return 0 em caso de sucesso, 1 em caso de erro
 */
int (mouse_unsubscribe_int)();

/**
 * @brief Interrupt Handler do Rato.
 * Lê o estado do KBC e, se estiver tudo OK, extrai 1 byte da porta 0x60.
 */
void (mouse_ih)();

/**
 * @brief Envia um comando diretamente para o rato (via KBC).
 * Faz o envio do comando 0xD4 para a porta 0x64, seguido do comando
 * para a porta 0x60 e espera pelo byte de reconhecimento (ACK).
 * @param cmd O comando a enviar ao rato (ex: 0xF4 ou 0xF5)
 * @return 0 em caso de sucesso (recebeu 0xFA), 1 em caso de erro
 */
int (mouse_write_cmd)(uint8_t cmd);

#endif /* _LCOM_MOUSE_H_ */
