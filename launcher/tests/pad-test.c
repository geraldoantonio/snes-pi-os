/*
 * Testes dos controles, sem tela nem /dev/input:
 *   - direcional digital a partir de eixos e do hat (src/input_axis.h).
 *
 * Uso: pad-test
 */
#include "../src/input_axis.h"

#include <stdio.h>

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

int main(void)
{
	test_axis();
	if (fails) {
		fprintf(stderr, "pad-test: %d falha(s)\n", fails);
		return 1;
	}
	printf("pad-test: ok\n");
	return 0;
}
