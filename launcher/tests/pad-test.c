/*
 * Testes dos controles, sem tela nem /dev/input:
 *   - direcional digital a partir de eixos e do hat (src/input_axis.h);
 *   - numeração dos botões como o SDL 1.2 e o snes9x.cfg gerado (src/padcfg.c).
 *
 * Uso: pad-test SNES9X_CFG_BASE PASTA_TEMPORARIA
 */
#include "../src/input_axis.h"
#include "../src/padcfg.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;

#define CHECK(cond, ...) do { \
	if (!(cond)) { \
		fails++; \
		fprintf(stderr, "FALHOU %s:%d: ", __FILE__, __LINE__); \
		fprintf(stderr, __VA_ARGS__); \
		fputc('\n', stderr); \
	} \
} while (0)

static void test_axis(void)
{
	/* hat dos controles de Xbox (xpad): -1 a 1 */
	CHECK(axis_dir(-1, 1, -1) == -1, "hat -1");
	CHECK(axis_dir(-1, 1, 0) == 0, "hat 0");
	CHECK(axis_dir(-1, 1, 1) == 1, "hat +1");
	/* controle genérico estilo SNES: 0 a 255, centro em 127 ou 128 */
	CHECK(axis_dir(0, 255, 0) == -1, "0..255: 0");
	CHECK(axis_dir(0, 255, 63) == -1, "0..255: 63");
	CHECK(axis_dir(0, 255, 64) == 0, "0..255: 64");
	CHECK(axis_dir(0, 255, 127) == 0, "0..255: 127");
	CHECK(axis_dir(0, 255, 128) == 0, "0..255: 128");
	CHECK(axis_dir(0, 255, 191) == 0, "0..255: 191");
	CHECK(axis_dir(0, 255, 192) == 1, "0..255: 192");
	CHECK(axis_dir(0, 255, 255) == 1, "0..255: 255");
	/* analógico do Xbox: -32768 a 32767 */
	CHECK(axis_dir(-32768, 32767, -32768) == -1, "analógico mínimo");
	CHECK(axis_dir(-32768, 32767, -8000) == 0, "analógico perto do centro");
	CHECK(axis_dir(-32768, 32767, 0) == 0, "analógico no centro");
	CHECK(axis_dir(-32768, 32767, 8000) == 0, "analógico perto do centro (+)");
	CHECK(axis_dir(-32768, 32767, 32767) == 1, "analógico máximo");
	/* faixa vazia ou invertida: sem direção */
	CHECK(axis_dir(0, 0, 0) == 0, "faixa vazia");
	CHECK(axis_dir(5, 1, 3) == 0, "faixa invertida");
}

/* Códigos do linux/input-event-codes.h */
enum {
	K_BTN_0 = 0x100, K_TRIGGER = 0x120, K_BASE6 = 0x12b,
	K_A = 0x130, K_B = 0x131, K_X = 0x133, K_Y = 0x134, K_TL = 0x136, K_TR = 0x137,
	K_SELECT = 0x13a, K_START = 0x13b, K_MODE = 0x13c, K_THUMBL = 0x13d, K_THUMBR = 0x13e,
	K_ENTER = 28,
};

/* Botões do Pico com o GP2040-CE em modo XInput (xpad, 045e:028e) */
static void keys_xpad(unsigned char *k)
{
	static const int codes[] = { K_A, K_B, K_X, K_Y, K_TL, K_TR, K_SELECT, K_START,
				     K_MODE, K_THUMBL, K_THUMBR };
	memset(k, 0, PADCFG_KEYS);
	for (size_t i = 0; i < sizeof(codes) / sizeof(codes[0]); i++)
		k[codes[i]] = 1;
}

/* Controle genérico estilo SNES (hid-generic): BTN_TRIGGER até BTN_BASE6, 12 botões */
static void keys_generic(unsigned char *k, int nbuttons)
{
	memset(k, 0, PADCFG_KEYS);
	for (int i = 0; i < nbuttons; i++)
		k[K_TRIGGER + i] = 1;
}

/* Valor de chave=... na seção [secao] do texto; -999 se não achou */
static int value(const char *text, const char *section, const char *key)
{
	char hdr[64], pat[64];
	snprintf(hdr, sizeof(hdr), "[%s]\n", section);
	snprintf(pat, sizeof(pat), "\n%s=", key);
	const char *s = strstr(text, hdr);
	if (!s)
		return -999;
	const char *end = strstr(s + 1, "\n[");
	const char *v = strstr(s, pat);
	if (!v || (end && v > end))
		return -999;
	return atoi(v + strlen(pat));
}

/* Quantas linhas do texto são exatamente o cabeçalho hdr (ex.: "[Joystick]") */
static int count(const char *text, const char *hdr)
{
	int n = 0;
	size_t l = strlen(hdr);
	for (const char *p = text; (p = strstr(p, hdr)) != NULL; p++)
		n += (p == text || p[-1] == '\n') && (p[l] == '\n' || p[l] == 0);
	return n;
}

static char *slurp(const char *path)
{
	FILE *f = fopen(path, "rb");
	if (!f)
		return NULL;
	static char buf[16384];
	size_t n = fread(buf, 1, sizeof(buf) - 1, f);
	fclose(f);
	buf[n] = 0;
	return buf;
}

static void test_sdl_numbering(void)
{
	static padcfg_keys_t k;
	keys_xpad(k);
	CHECK(padcfg_sdl_button(k, K_A) == 0, "xpad: A é o 0");
	CHECK(padcfg_sdl_button(k, K_SELECT) == 6, "xpad: Select (Back) é o 6");
	CHECK(padcfg_sdl_button(k, K_START) == 7, "xpad: Start é o 7");
	CHECK(padcfg_sdl_button(k, K_THUMBR) == 10, "xpad: R3 é o 10");
	CHECK(padcfg_sdl_button(k, K_TRIGGER) == -1, "xpad: não tem BTN_TRIGGER");
	CHECK(padcfg_sdl_button(k, K_ENTER) == -1, "tecla fora dos botões");
	/* o SDL numera os botões de BTN_MISC (BTN_0...) depois dos de joystick */
	keys_generic(k, 10);
	k[K_BTN_0] = 1;
	CHECK(padcfg_sdl_button(k, K_TRIGGER) == 0, "genérico: BTN_TRIGGER é o 0");
	CHECK(padcfg_sdl_button(k, K_TRIGGER + 9) == 9, "genérico: BTN_BASE4 é o 9");
	CHECK(padcfg_sdl_button(k, K_BTN_0) == 10, "BTN_0 vem depois dos botões de joystick");
}

static void test_map(void)
{
	static padcfg_keys_t k;
	int b[PADCFG_N];
	/* Xbox, pela posição dos botões: A do Xbox = B do SNES, B = A, X = Y, Y = X */
	keys_xpad(k);
	CHECK(padcfg_map(k, b) == 1, "xpad é Xbox");
	CHECK(b[PADCFG_A] == 1 && b[PADCFG_B] == 0 && b[PADCFG_X] == 3 && b[PADCFG_Y] == 2,
	      "xpad A B X Y = %d %d %d %d", b[PADCFG_A], b[PADCFG_B], b[PADCFG_X], b[PADCFG_Y]);
	CHECK(b[PADCFG_L] == 4 && b[PADCFG_R] == 5 && b[PADCFG_SELECT] == 6 && b[PADCFG_START] == 7,
	      "xpad L R Select Start = %d %d %d %d", b[PADCFG_L], b[PADCFG_R], b[PADCFG_SELECT], b[PADCFG_START]);
	/* genérico estilo SNES (Knup KP-3124): a numeração que o snes9x.cfg sempre teve */
	keys_generic(k, 12);
	CHECK(padcfg_map(k, b) == 0, "genérico não é Xbox");
	CHECK(b[PADCFG_A] == 1 && b[PADCFG_B] == 2 && b[PADCFG_X] == 0 && b[PADCFG_Y] == 3 &&
	      b[PADCFG_L] == 4 && b[PADCFG_R] == 5 && b[PADCFG_SELECT] == 8 && b[PADCFG_START] == 9,
	      "genérico fora da numeração estilo SNES");
	/* sem controle: a mesma numeração */
	int g[PADCFG_N];
	padcfg_map(NULL, g);
	CHECK(memcmp(b, g, sizeof(b)) == 0, "sem controle = genérico");
	/* botão que falta vai para um número sem uso (23), não para o de outro */
	keys_generic(k, 4);
	padcfg_map(k, b);
	CHECK(b[PADCFG_Y] == 3 && b[PADCFG_L] == 23 && b[PADCFG_START] == 23,
	      "genérico de 4 botões: Y L Start = %d %d %d", b[PADCFG_Y], b[PADCFG_L], b[PADCFG_START]);
}

static void test_section(void)
{
	static padcfg_keys_t pads[2];
	char sec[2048];
	/* jogador 1 com o Pico (Xbox), jogador 2 com um controle estilo SNES */
	keys_xpad(pads[0]);
	keys_generic(pads[1], 12);
	CHECK(padcfg_section(sec, sizeof(sec), pads, 2) > 0, "seção não coube");
	CHECK(value(sec, "Joystick", "START_1") == 7, "START_1");
	CHECK(value(sec, "Joystick", "SELECT_1") == 6, "SELECT_1");
	CHECK(value(sec, "Joystick", "A_1") == 1, "A_1");
	CHECK(value(sec, "Joystick", "START_2") == 9, "START_2");
	CHECK(value(sec, "Joystick", "A_2") == 1, "A_2");
	CHECK(value(sec, "Joystick", "X_2") == 0, "X_2");
	CHECK(value(sec, "Joystick", "QSAVE") == 28, "QSAVE fora dos botões");
	/* Home do Xbox sai do jogo: QUIT no controle 1, QUIT_2 no 2 */
	CHECK(value(sec, "Joystick", "QUIT") == 8, "QUIT no Home do controle 1: %d",
	      value(sec, "Joystick", "QUIT"));
	CHECK(value(sec, "Joystick", "QUIT_2") == 31, "QUIT_2 com controle 2 estilo SNES: %d",
	      value(sec, "Joystick", "QUIT_2"));
	/* controle estilo SNES: fora dos botões (o 8 dele é o Select) */
	keys_generic(pads[0], 12);
	keys_xpad(pads[1]);
	padcfg_section(sec, sizeof(sec), pads, 2);
	CHECK(value(sec, "Joystick", "QUIT") == 31, "QUIT com controle 1 estilo SNES: %d",
	      value(sec, "Joystick", "QUIT"));
	CHECK(value(sec, "Joystick", "QUIT_2") == 8, "QUIT_2 no Home do controle 2: %d",
	      value(sec, "Joystick", "QUIT_2"));
	/* os dois Picos do painel */
	keys_xpad(pads[0]);
	padcfg_section(sec, sizeof(sec), pads, 2);
	CHECK(value(sec, "Joystick", "QUIT") == 8 && value(sec, "Joystick", "QUIT_2") == 8,
	      "dois Picos: QUIT %d, QUIT_2 %d", value(sec, "Joystick", "QUIT"), value(sec, "Joystick", "QUIT_2"));
	/* Xbox sem Home, ou controle 2 ausente: fora dos botões */
	pads[0][K_MODE] = 0;
	padcfg_section(sec, sizeof(sec), pads, 1);
	CHECK(value(sec, "Joystick", "QUIT") == 31, "QUIT sem Home: %d", value(sec, "Joystick", "QUIT"));
	CHECK(value(sec, "Joystick", "QUIT_2") == 31, "QUIT_2 sem controle 2: %d",
	      value(sec, "Joystick", "QUIT_2"));
	keys_xpad(pads[0]);
	keys_generic(pads[1], 12);
	padcfg_section(sec, sizeof(sec), pads, 2);
	CHECK(value(sec, "Joystick", "JA_LR") == 0 && value(sec, "Joystick", "JA_UD") == 1, "eixos");
	CHECK(count(sec, "[Joystick]") == 1, "um cabeçalho só");
	/* buffer pequeno: falha em vez de cortar */
	char small[64];
	CHECK(padcfg_section(small, sizeof(small), pads, 2) == -1, "buffer pequeno");
}

static void test_write(const char *base, const char *dir)
{
	char path[600], out[600];
	/* base de teste: a seção [Joystick] antiga some, o resto fica igual */
	snprintf(path, sizeof(path), "%s/pad-test-base.cfg", dir);
	snprintf(out, sizeof(out), "%s/pad-test-out.cfg", dir);
	FILE *f = fopen(path, "w");
	CHECK(f != NULL, "não criou %s", path);
	if (!f)
		return;
	fputs("# topo\n[Keyboard]\nA_1=99\n\n[Joystick]\nA_1=7\nANTIGO=1\n[Graphics]\nDisplayEffect=0", f);
	fclose(f);
	static padcfg_keys_t pads[1];
	char sec[2048];
	keys_xpad(pads[0]);
	padcfg_section(sec, sizeof(sec), pads, 1);
	CHECK(padcfg_write(path, out, sec) == 0, "padcfg_write");
	char *t = slurp(out);
	CHECK(t != NULL, "não leu %s", out);
	if (t) {
		CHECK(strncmp(t, "# topo\n[Keyboard]\nA_1=99\n", 25) == 0, "começo da base mudou");
		CHECK(strstr(t, "[Graphics]\nDisplayEffect=0\n") != NULL, "[Graphics] sumiu");
		CHECK(strstr(t, "ANTIGO") == NULL, "seção [Joystick] antiga ficou");
		CHECK(count(t, "[Joystick]") == 1, "[Joystick] repetida");
		CHECK(value(t, "Joystick", "A_1") == 1 && value(t, "Keyboard", "A_1") == 99, "valores");
	}
	CHECK(padcfg_write("/nao/existe.cfg", out, sec) == -1, "base inexistente");

	/*
	 * Base de verdade (overlay): sem controle, a seção gerada é igual à
	 * [Joystick] da base, que é o que vale se o launcher não gravar.
	 */
	char *b = slurp(base);
	CHECK(b != NULL, "não leu a base %s", base);
	if (!b)
		return;
	char copy[16384];
	snprintf(copy, sizeof(copy), "%s", b);
	padcfg_section(sec, sizeof(sec), NULL, 0);
	static const char *keys[] = { "A_1", "B_1", "X_1", "Y_1", "L_1", "R_1", "START_1", "SELECT_1",
				      "A_2", "B_2", "X_2", "Y_2", "L_2", "R_2", "START_2", "SELECT_2",
				      "LEFT_1", "RIGHT_1", "UP_1", "DOWN_1", "LEFT_2", "RIGHT_2", "UP_2", "DOWN_2",
				      "QUIT", "QUIT_2", "ACCEL", "QLOAD", "QSAVE", "JA_LR", "JA_UD" };
	for (size_t i = 0; i < sizeof(keys) / sizeof(keys[0]); i++)
		CHECK(value(copy, "Joystick", keys[i]) == value(sec, "Joystick", keys[i]),
		      "base e gerado diferem em %s: %d e %d", keys[i],
		      value(copy, "Joystick", keys[i]), value(sec, "Joystick", keys[i]));
	CHECK(padcfg_write(base, out, sec) == 0, "padcfg_write com a base de verdade");
	t = slurp(out);
	if (t) {
		CHECK(count(t, "[Joystick]") == 1 && count(t, "[Keyboard]") == 1 &&
		      count(t, "[Graphics]") == 1 && count(t, "[Sound]") == 1, "seções da base");
		CHECK(value(t, "Keyboard", "QUIT") == 27, "Esc continua saindo do jogo");
	}
}

int main(int argc, char **argv)
{
	if (argc != 3) {
		fprintf(stderr, "uso: pad-test SNES9X_CFG_BASE PASTA_TEMPORARIA\n");
		return 2;
	}
	test_axis();
	test_sdl_numbering();
	test_map();
	test_section();
	test_write(argv[1], argv[2]);
	if (fails) {
		fprintf(stderr, "pad-test: %d falha(s)\n", fails);
		return 1;
	}
	printf("pad-test: ok\n");
	return 0;
}
