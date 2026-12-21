#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>

int	main(int ac, char **av)
{
	if (ac != 4)
		return (1);

	int		w = atoi(av[1]);
	int		h = atoi(av[2]);
	int		iter = atoi(av[3]);
	char	*board = calloc(w * h, sizeof(char));
	char	*next = calloc(w * h, sizeof(char));
	int		x = 0, y = 0, draw = 0;
	char	c;

	while (read(0, &c, 1) == 1)
	{
		if (c == 'w' && y > 0)
			y--;
		else if (c == 's' && y < h - 1)
			y++;
		else if (c == 'a' && x > 0)
			x--;
		else if (c == 'd' && x < w - 1)
			x++;
		else if (c == 'x')
			draw = !draw;
		if (draw && (c == 'w' || c == 'a' || c == 's' || c == 'd' || c == 'x'))
			board[y * w + x] = 1;
	}

	while (iter--)
	{
		for (int i = 0; i < h; i++)
		{
			for (int j = 0; j < w; j++)
			{
				int n = 0;
				for (int di = -1; di <= 1; di++)
					for (int dj = -1; dj <= 1; dj++)
						if ((di || dj) && i + di >= 0 && i + di < h && j + dj >= 0 && j + dj < w)
							n += board[(i + di) * w + (j + dj)];
				next[i * w + j] = (n == 3 || (board[i * w + j] && n == 2));
			}
		}
		char *tmp = board;
		board = next;
		next = tmp;
	}

	for (int i = 0; i < h; i++)
	{
		for (int j = 0; j < w; j++)
			putchar(board[i * w + j] ? '0' : ' ');
		putchar('\n');
	}
	free(board);
	free(next);
	return (0);
}