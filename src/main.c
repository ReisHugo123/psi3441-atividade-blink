#include <stdint.h>

/* =================================================================
 * Enderecos absolutos dos registradores do KL25Z (Reference Manual)
 *
 * SIM_SCGC5  (0x40048038): habilita o clock dos modulos PORT.
 *                          Bit 10 = PORTB.
 * PORTB_PCR19 (0x4004A04C): controle do pino 19 do PORTB. Os bits
 *                           [10:8] (MUX) selecionam a funcao de
 *                           multiplexacao. MUX = 001 = GPIO.
 * GPIOB_PDDR (0x400FF054): direcao de cada bit do GPIOB.
 *                          0 = entrada, 1 = saida.
 * GPIOB_PSOR (0x400FF044): escrever 1 em um bit coloca o pino em
 *                          nivel ALTO (Set).
 * GPIOB_PCOR (0x400FF048): escrever 1 em um bit coloca o pino em
 *                          nivel BAIXO (Clear).
 * ================================================================= */
#define SIM_SCGC5     (*((volatile uint32_t *)0x40048038))
#define PORTB_PCR19   (*((volatile uint32_t *)0x4004A04C))
#define GPIOB_PDDR    (*((volatile uint32_t *)0x400FF054))
#define GPIOB_PSOR    (*((volatile uint32_t *)0x400FF044))
#define GPIOB_PCOR    (*((volatile uint32_t *)0x400FF048))

/* Mascaras */
#define SIM_SCGC5_PORTB_MASK   (1U << 10)   /* bit que habilita PORTB    */
#define PORT_PCR_MUX_GPIO      (1U << 8)    /* MUX[10:8] = 001 (GPIO)    */
#define PIN19_MASK             (1U << 19)   /* mascara do pino 19        */

/* Prototipo da funcao de espera por software */
static void delayMs(int n);

int main(void)
{
        /* (1) Habilita o clock do PORTB (SIM_SCGC5 bit 10). */
        SIM_SCGC5 |= SIM_SCGC5_PORTB_MASK;

        /* (2) Configura o Pin Control Register do PTB19 com MUX = GPIO.
         *     A escrita direta (em vez de OR) zera os demais campos do
         *     PCR (pull, drive strength), o que e adequado para a
         *     configuracao padrao do LED.
         */
        PORTB_PCR19 = PORT_PCR_MUX_GPIO;

        /* (3) Configura o PTB19 como saida (bit 19 do PDDR = 1). */
        GPIOB_PDDR |= PIN19_MASK;

        /* O LED RGB e active low (anodo em 3,3 V, catodo no pino).
         * Inicia o pino em nivel ALTO para garantir LED apagado.
         */
        GPIOB_PSOR = PIN19_MASK;

        while (1) {
                /* (4) Acende o LED: coloca PTB19 em nivel BAIXO. */
                GPIOB_PCOR = PIN19_MASK;

                /* (5) Espera de 1000 ms. */
                delayMs(1000);

                /* (6) Apaga o LED: coloca PTB19 em nivel ALTO. */
                GPIOB_PSOR = PIN19_MASK;

                /* (7) Espera de 1000 ms. */
                delayMs(1000);
        }

        return 0;
}

/* =================================================================
 * delayMs: bloqueio por loop calibrado em ciclos de CPU.
 *
 * O slide da atividade adota j < 7000 assumindo o clock default
 * do KL25Z em modo FEI (~21 MHz). Como o Zephyr 4.2 inicializa o
 * micro a 48 MHz via PLL/FLL, a estimativa inicial foi:
 *
 *     7000 iter * (48 MHz / 21 MHz) ~= 16000 iter por ms.
 *
 * Esse valor superestimou o tempo por iteracao. Com as variaveis
 * declaradas volatile, o compilador gera load/store em memoria a
 * cada passo, o que no Cortex-M0+ custa cerca de 12 ciclos por
 * iteracao (em vez dos ~3 estimados). Medindo o periodo real do
 * pisca-LED, o fator de correcao observado foi 3,94:
 *
 *     16000 / 3,94 ~= 4060 iter por ms.
 *
 * Esse e o valor final adotado.
 * ================================================================ */

static void delayMs(int n)
{
        volatile int i;
        volatile int j;

        for (i = 0; i < n; i++) {
                for (j = 0; j < 4060; j++) {
                        /* corpo vazio: gasta ciclos                  */
                }
        }
}