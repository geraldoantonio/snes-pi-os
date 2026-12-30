/* snes9x.cfg do jogo pela numeração dos controles ligados (ver padcfg.h). */
#include "padcfg.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifdef __linux__
#include <linux/input.h>
#else
/* Códigos do linux/input-event-codes.h (ABI do kernel), para os testes fora do Linux */
#define KEY_MAX 0x2ff
#define BTN_MISC 0x100
#define BTN_JOYSTICK 0x120
#define BTN_TRIGGER 0x120
#define BTN_THUMB 0x121
#define BTN_THUMB2 0x122
#define BTN_TOP 0x123
#define BTN_TOP2 0x124
#define BTN_PINKIE 0x125
#define BTN_BASE3 0x128
#define BTN_BASE4 0x129
#define BTN_A 0x130
#define BTN_B 0x131
#define BTN_X 0x133
#define BTN_Y 0x134
#define BTN_TL 0x136
#define BTN_TR 0x137
#define BTN_SELECT 0x13a
#define BTN_START 0x13b
#define BTN_MODE 0x13c
#endif

_Static_assert(PADCFG_KEYS == KEY_MAX + 1, "PADCFG_KEYS tem de ser KEY_MAX + 1");

/*
 * Botão que nenhum controle tem, para o botão do SNES que faltar: o PiSNES
 * guarda 32 botões por joystick, e 24 a 31 já são os atalhos e o
 * direcional como botões, sem uso.
 */
#define NO_BUTTON 23

/*
 * Botões do SNES na ordem PADCFG_*: A B X Y L R Select Start.
 *
 * Xbox, pelos nomes do xpad, pela posição dos botões no controle do
 * SNES: o A do Xbox (baixo) é o B do SNES, o B (direita) é o A, o X
 * (esquerda) é o Y e o Y (cima) é o X. O xpad dá BTN_X ao botão X e
 * BTN_Y ao Y; os drivers de PlayStation dão BTN_Y (BTN_WEST) ao
 * quadrado, e lá X e Y do SNES ficam trocados (verificar).
 *
 * Genérico estilo SNES (Knup KP-3124, firmware do controle arcade): X = 0,
 * A = 1, B = 2, Y = 3, L = 4, R = 5, Select = 8, Start = 9.
 */
static const int XBOX[PADCFG_N] = {
	BTN_B, BTN_A, BTN_Y, BTN_X, BTN_TL, BTN_TR, BTN_SELECT, BTN_START
};
static const int GENERIC[PADCFG_N] = {
	BTN_THUMB, BTN_THUMB2, BTN_TRIGGER, BTN_TOP, BTN_TOP2, BTN_PINKIE, BTN_BASE3, BTN_BASE4
};

int padcfg_sdl_button(const unsigned char *keys, int code)
{
	if (code < BTN_MISC || code >= KEY_MAX || !keys[code])
		return -1;
	/*
	 * Mesma ordem do SDL 1.2 (src/joystick/linux/SDL_sysjoystick.c): de
	 * BTN_JOYSTICK até KEY_MAX e depois de BTN_MISC até BTN_JOYSTICK, um
	 * número para cada botão que o controle tem.
	 */
	int n = 0;
	for (int i = BTN_JOYSTICK; i < KEY_MAX; i++) {
		if (i == code)
			return n;
		n += keys[i] != 0;
	}
	for (int i = BTN_MISC; i < BTN_JOYSTICK; i++) {
		if (i == code)
			return n;
		n += keys[i] != 0;
	}
	return -1;
}

int padcfg_map(const unsigned char *keys, int out[PADCFG_N])
{
	int xbox = keys && keys[BTN_A];
	for (int k = 0; k < PADCFG_N; k++) {
		int b;
		if (!keys)
			b = GENERIC[k] - BTN_JOYSTICK;
		else
			b = padcfg_sdl_button(keys, xbox ? XBOX[k] : GENERIC[k]);
		out[k] = b < 0 || b >= NO_BUTTON ? NO_BUTTON : b;
	}
	return xbox;
}

int padcfg_section(char *buf, size_t len, const padcfg_keys_t *pads, int npads)
{
	static const char *const name[PADCFG_N] = { "A", "B", "X", "Y", "L", "R", "SELECT", "START" };
	size_t n = 0;
	int w;
#define OUT(...) do { \
		w = snprintf(buf + (n < len ? n : len), n < len ? len - n : 0, __VA_ARGS__); \
		if (w < 0) \
			return -1; \
		n += (size_t)w; \
	} while (0)

	if (npads < 0)
		npads = 0;
	if (npads > PADCFG_MAX)
		npads = PADCFG_MAX;
	int btn[PADCFG_MAX][PADCFG_N], xbox[PADCFG_MAX];
	for (int p = 0; p < PADCFG_MAX; p++)
		xbox[p] = padcfg_map(p < npads ? pads[p] : NULL, btn[p]);

	OUT("[Joystick]\n");
	OUT("# Gerada pelo snespi-launcher antes do jogo, pelos controles ligados (src/padcfg.c)\n");
	for (int p = 0; p < PADCFG_MAX; p++)
		OUT("# controle %d: %s\n", p + 1,
		    p >= npads ? "nenhum (numeração estilo SNES)" :
		    xbox[p] ? "Xbox (convenção do kernel)" : "genérico estilo SNES");
	/*
	 * Atalhos em botões que os controles não têm (o QSAVE=9 do modelo do
	 * PiSNES era o Start dos controles estilo SNES): Select + Start sai,
	 * Select + R grava e Select + L carrega o estado. QUIT (controle 1) e
	 * QUIT_2 (controle 2, patch 0008 do PiSNES) saem do jogo como Select +
	 * Start, gravando o save: num controle de Xbox, ficam no Home (BTN_MODE).
	 */
	int quit[PADCFG_MAX];
	for (int p = 0; p < PADCFG_MAX; p++) {
		quit[p] = 31;
		if (p < npads && xbox[p]) {
			int home = padcfg_sdl_button(pads[p], BTN_MODE);
			if (home >= 0 && home < NO_BUTTON)
				quit[p] = home;
		}
	}
	OUT("QUIT=%d\nQUIT_2=%d\nACCEL=30\nQLOAD=29\nQSAVE=28\n", quit[0], quit[1]);
	/* direcional nos eixos 0 e 1; o hat (Xbox) o PiSNES lê à parte */
	OUT("JA_LR=0\nJA_UD=1\n");
	for (int p = 0; p < PADCFG_MAX; p++) {
		for (int k = 0; k < PADCFG_N; k++)
			OUT("%s_%d=%d\n", name[k], p + 1, btn[p][k]);
		/* direcional como botões: sem uso */
		OUT("LEFT_%d=24\nRIGHT_%d=25\nUP_%d=26\nDOWN_%d=27\n", p + 1, p + 1, p + 1, p + 1);
	}
#undef OUT
	if (n >= len)
		return -1;
	return (int)n;
}

int padcfg_write(const char *base, const char *out, const char *section)
{
	char tmp[512];
	if (snprintf(tmp, sizeof(tmp), "%s.tmp", out) >= (int)sizeof(tmp))
		return -1;
	FILE *in = fopen(base, "r");
	if (!in)
		return -1;
	FILE *o = fopen(tmp, "w");
	if (!o) {
		fclose(in);
		return -1;
	}
	/* copia tudo menos a seção [Joystick] (do cabeçalho dela até o próximo) */
	char line[512];
	int skip = 0, bol = 1;
	while (fgets(line, sizeof(line), in)) {
		if (bol && line[0] == '[')
			skip = strncmp(line, "[Joystick]", 10) == 0;
		if (!skip)
			fputs(line, o);
		bol = strchr(line, '\n') != NULL;	/* linha longa: o resto não é cabeçalho */
	}
	fputc('\n', o);
	fputs(section, o);
	int err = ferror(in) || ferror(o);
	fclose(in);
	if (fclose(o) != 0)
		err = 1;
	if (err || rename(tmp, out) != 0) {
		unlink(tmp);
		return -1;
	}
	return 0;
}
