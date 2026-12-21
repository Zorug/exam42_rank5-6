/*
** life (versao compacta, tudo dentro do main)
**
** Uso: ./life width height iterations   (comandos lidos do stdin)
**
** Fluxo:
**   1. le os argumentos e cria dois tabuleiros (board e next)
**   2. le o stdin (w a s d x) e desenha a configuracao inicial
**   3. repete 'iter' vezes: calcula a proxima geracao em next e troca os dois
**   4. imprime o resultado e libera a memoria
*/

#include <stdlib.h>   /* atoi, calloc, free   */
#include <unistd.h>   /* read                 */
#include <stdio.h>    /* putchar              */

int	main(int ac, char **av)
{
	/* ac = nome do programa + 3 argumentos = 4. Senao, uso errado. */
	if (ac != 4)
		return (1);

	int		w = atoi(av[1]);      /* largura  (numero de colunas) */
	int		h = atoi(av[2]);      /* altura   (numero de linhas)  */
	int		iter = atoi(av[3]);   /* numero de geracoes a simular */

	/*
	** Aqui o tabuleiro NAO e char** (matriz de ponteiros): e um unico vetor
	** "achatado" de w*h posicoes. A celula da linha y e coluna x fica na
	** posicao  y * w + x  (cada linha ocupa w posicoes seguidas).
	** calloc ja inicializa tudo a 0, e aqui 0 = celula morta, 1 = viva.
	** (Por isso nao e preciso um ciclo para "limpar" o tabuleiro.)
	*/
	char	*board = calloc(w * h, sizeof(char));   /* geracao atual     */
	char	*next = calloc(w * h, sizeof(char));    /* proxima geracao   */

	/* posicao da "caneta": x = coluna, y = linha; draw: 0 = levantada, 1 = abaixada */
	int		x = 0, y = 0, draw = 0;
	char	c;    /* caractere lido do stdin */

	/* ---------- Fase 1: desenhar a configuracao inicial ---------- */

	/* read devolve 1 enquanto le um byte; 0 no fim da entrada (EOF) */
	while (read(0, &c, 1) == 1)
	{
		/* Movimentos: so andam se nao sairem do tabuleiro.
		   Se o movimento for bloqueado pela borda, a condicao falha e o
		   programa passa para o proximo else if (que tambem falha), ou seja,
		   a caneta simplesmente fica onde esta. */
		if (c == 'w' && y > 0)              /* cima: linha diminui   */
			y--;
		else if (c == 's' && y < h - 1)     /* baixo: linha aumenta  */
			y++;
		else if (c == 'a' && x > 0)         /* esquerda: coluna diminui */
			x--;
		else if (c == 'd' && x < w - 1)     /* direita: coluna aumenta  */
			x++;
		else if (c == 'x')                  /* levanta/abaixa a caneta  */
			draw = !draw;

		/*
		** Se a caneta esta abaixada E o caractere era um comando valido,
		** marca a celula atual como viva. O teste do caractere serve para
		** ignorar lixo como o '\n' do echo, sem "estragar" o resto da leitura.
		** Como vem depois dos ifs acima, o 'x' que abaixa a caneta tambem
		** desenha a celula onde ela esta (exigido pelos exemplos do enunciado).
		** Mesmo um movimento bloqueado pela borda desenha (na mesma posicao).
		*/
		if (draw && (c == 'w' || c == 'a' || c == 's' || c == 'd' || c == 'x'))
			board[y * w + x] = 1;
	}

	/* ---------- Fase 2: simular as geracoes ---------- */

	/* while (iter--): testa iter e depois decrementa. Roda exatamente 'iter'
	   vezes; com iter = 0 nao roda nenhuma e imprime so o desenho inicial. */
	while (iter--)
	{
		/* Percorre todas as celulas (i = linha, j = coluna) */
		for (int i = 0; i < h; i++)
		{
			for (int j = 0; j < w; j++)
			{
				int n = 0;   /* numero de vizinhos vivos de (i, j) */

				/* Percorre o quadrado 3x3 ao redor da celula (di, dj em -1..1) */
				for (int di = -1; di <= 1; di++)
					for (int dj = -1; dj <= 1; dj++)
						/*
						** (di || dj): ignora (0,0), que e a propria celula.
						** O resto verifica que o vizinho esta dentro do
						** tabuleiro (fora = morto, por isso nao conta).
						** Como vivo = 1 e morto = 0, basta SOMAR o valor
						** do vizinho para contar os vivos.
						*/
						if ((di || dj) && i + di >= 0 && i + di < h && j + dj >= 0 && j + dj < w)
							n += board[(i + di) * w + (j + dj)];

				/*
				** Regras de Conway numa unica expressao (resultado 1 ou 0):
				**   - 3 vizinhos            -> viva (nasce ou sobrevive)
				**   - ja viva com 2 vizinhos -> continua viva
				**   - qualquer outro caso   -> morta
				** Escreve em next (e nao em board) para nao estragar a
				** contagem das celulas seguintes na mesma geracao.
				*/
				next[i * w + j] = (n == 3 || (board[i * w + j] && n == 2));
			}
		}

		/* Troca os ponteiros: next (a nova geracao) passa a ser o board
		   atual, e o board antigo vira o espaco de trabalho da proxima
		   volta. Nao copia nada, so troca enderecos. Nao e preciso limpar
		   next, porque a proxima volta reescreve TODAS as celulas. */
		char *tmp = board;
		board = next;
		next = tmp;
	}

	/* ---------- Fase 3: imprimir e liberar ---------- */

	for (int i = 0; i < h; i++)
	{
		for (int j = 0; j < w; j++)
			putchar(board[i * w + j] ? '0' : ' ');   /* vivo: '0' (zero) | morto: espaco */
		putchar('\n');                                 /* fim da linha */
	}

	/* Liberta os dois blocos. Apos as trocas de ponteiros, board e next
	   ainda apontam para os dois blocos originais (so trocaram de papel). */
	free(board);
	free(next);
	return (0);
}
