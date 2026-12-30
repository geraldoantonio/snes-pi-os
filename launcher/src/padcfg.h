/*
 * snes9x.cfg do jogo, gerado antes de cada partida pela numeração dos
 * controles ligados.
 *
 * O PiSNES lê os botões do joystick pelo número que o SDL 1.2 dá a cada um,
 * e esse número depende do driver: num controle genérico estilo SNES
 * (BTN_TRIGGER...) o Start é o 9; num de Xbox (xpad, BTN_A...) é o 7. O
 * launcher vê os botões de cada controle no evdev, numera como o SDL e
 * escreve a seção [Joystick] com o número certo de cada botão do SNES.
 */
#ifndef PADCFG_H
#define PADCFG_H

#include <stddef.h>

#define PADCFG_KEYS 0x300	/* KEY_MAX + 1, do linux/input-event-codes.h */
#define PADCFG_MAX 2		/* o PiSNES só abre os dois primeiros joysticks */

/* keys[code] != 0: o controle tem a tecla ou botão code (EV_KEY) */
typedef unsigned char padcfg_keys_t[PADCFG_KEYS];

/* Botões do SNES, na ordem das chaves do snes9x.cfg */
enum { PADCFG_A, PADCFG_B, PADCFG_X, PADCFG_Y, PADCFG_L, PADCFG_R,
       PADCFG_SELECT, PADCFG_START, PADCFG_N };

/* Número que o SDL 1.2 dá ao botão code de um controle, ou -1 se ele não tem */
int padcfg_sdl_button(const unsigned char *keys, int code);

/*
 * Número no SDL de cada botão do SNES (out[PADCFG_*]) para um controle;
 * keys NULL é "sem controle" (numeração do estilo SNES). Devolve 1 se o
 * controle segue a convenção do kernel (Xbox), 0 se é genérico.
 */
int padcfg_map(const unsigned char *keys, int out[PADCFG_N]);

/* Seção [Joystick] para npads controles (0 a PADCFG_MAX); tamanho ou -1 */
int padcfg_section(char *buf, size_t len, const padcfg_keys_t *pads, int npads);

/*
 * Copia o arquivo base para out, trocando a seção [Joystick] dele por
 * section (gravação por arquivo temporário + rename). 0 ou -1.
 */
int padcfg_write(const char *base, const char *out, const char *section);

#endif
