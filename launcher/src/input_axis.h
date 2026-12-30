/* Eixo analógico ou hat convertido em direcional digital. */
#ifndef INPUT_AXIS_H
#define INPUT_AXIS_H

/*
 * Devolve -1, 0 ou +1 para um valor de um eixo que vai de min a max: o
 * quarto de baixo da faixa é -1, o de cima é +1 e a metade do meio é a zona
 * morta. As contas são multiplicadas por 4 em vez de dividir a faixa: no hat
 * dos controles de Xbox (-1 a 1), um quarto da faixa arredondado daria zero,
 * e nenhuma direção seria reconhecida.
 */
static inline int axis_dir(int min, int max, int value)
{
	long long range = (long long)max - min, pos = (long long)value - min;
	if (range <= 0)
		return 0;
	if (4 * pos < range)
		return -1;
	if (4 * pos > 3 * range)
		return 1;
	return 0;
}

#endif
