#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>

/* Variaveis globais (comecam a zero): ids[fd] = id do cliente; max_fd = maior fd em uso; next_id = proximo id */
int ids[FD_SETSIZE], max_fd, next_id;
/* msgs[fd] = texto ainda sem \n; buf = dados do recv; head = frases "client N: " */
char *msgs[FD_SETSIZE], buf[4096], head[64];
/* afds = todos os fd ativos; rfds = com algo para ler; wfds = prontos para escrever */
fd_set afds, rfds, wfds;

/* Tira de *buf a primeira linha (com \n) para *msg e guarda o resto. Devolve 1, 0 (sem linha) ou -1 (sem memoria) */
int extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int	i;

	*msg = 0;
	if (*buf == 0)
		return (0);
	i = 0;
	/* Procura o primeiro \n */
	while ((*buf)[i])
	{
		if ((*buf)[i] == '\n')
		{
			/* Reserva espaco para o que vem depois do \n */
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (newbuf == 0)
				return (-1);
			strcpy(newbuf, *buf + i + 1);
			/* A linha fica em *msg, terminada a seguir ao \n */
			*msg = *buf;
			(*msg)[i + 1] = 0;
			*buf = newbuf;
			return (1);
		}
		i++;
	}
	return (0);
}

/* Junta add ao fim de buf numa nova string e liberta a antiga */
char *str_join(char *buf, char *add)
{
	char	*newbuf;
	int		len;

	if (buf == 0)
		len = 0;
	else
		len = strlen(buf);
	newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
	if (newbuf == 0)
		return (0);
	newbuf[0] = 0;
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}

/* Erro fatal: escreve no stderr (fd 2) e sai */
void fatal(void)
{
	write(2, "Fatal error\n", 12);
	exit(1);
}

/* Envia s a todos os fd prontos para escrita, menos ao autor */
void notify(int author, char *s)
{
	for (int fd = 0; fd <= max_fd; fd++)
		if (FD_ISSET(fd, &wfds) && fd != author)
			/* MSG_NOSIGNAL: nao morrer com SIGPIPE se a ligacao ja fechou */
			send(fd, s, strlen(s), MSG_NOSIGNAL);
}

int main(int ac, char **av)
{
	struct sockaddr_in a;

	/* O unico argumento e a porta */
	if (ac != 2)
	{
		write(2, "Wrong number of arguments\n", 26);
		return (1);
	}
	/* Cria o socket TCP */
	int server = socket(AF_INET, SOCK_STREAM, 0);
	if (server < 0)
		fatal();
	/* Preenche o endereco: IPv4, 127.0.0.1 e a porta */
	bzero(&a, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = htonl(2130706433);
	a.sin_port = htons(atoi(av[1]));
	/* Associa o socket ao endereco e comeca a escutar */
	if (bind(server, (struct sockaddr *)&a, sizeof(a)) || listen(server, 128))
		fatal();
	/* Para ja, o unico fd ativo e o do servidor */
	max_fd = server;
	FD_SET(server, &afds);
	/* Ciclo principal */
	while (1)
	{
		/* O select altera os conjuntos, por isso recebe copias */
		rfds = wfds = afds;
		if (select(max_fd + 1, &rfds, &wfds, NULL, NULL) < 0)
			continue;
		/* Trata cada fd que tem algo para ler */
		for (int fd = 0; fd <= max_fd; fd++)
		{
			if (!FD_ISSET(fd, &rfds))
				continue;
			/* CASO 1: cliente novo */
			if (fd == server)
			{
				int c = accept(server, NULL, NULL);
				if (c < 0)
					continue;
				if (c > max_fd)
					max_fd = c;
				/* Da-lhe o id seguinte e junta-o aos ativos */
				ids[c] = next_id++;
				FD_SET(c, &afds);
				/* Avisa os outros */
				sprintf(head, "server: client %d just arrived\n", ids[c]);
				notify(c, head);
				/* Volta ao select, porque os fd ativos mudaram */
				break;
			}
			/* Le os dados, deixando 1 byte para o \0 */
			int n = recv(fd, buf, sizeof(buf) - 1, 0);
			/* CASO 2: o cliente saiu (ou erro): avisa, limpa e fecha */
			if (n <= 0)
			{
				sprintf(head, "server: client %d just left\n", ids[fd]);
				notify(fd, head);
				free(msgs[fd]);
				msgs[fd] = NULL;
				FD_CLR(fd, &afds);
				close(fd);
				break;
			}
			/* CASO 3: chegaram dados: junta-os ao que ja havia */
			buf[n] = 0;
			msgs[fd] = str_join(msgs[fd], buf);
			if (!msgs[fd])
				fatal();
			char *line;
			int r;
			/* Envia cada linha completa com o prefixo do autor */
			while ((r = extract_message(&msgs[fd], &line)) == 1)
			{
				sprintf(head, "client %d: ", ids[fd]);
				notify(fd, head);
				notify(fd, line);
				free(line);
			}
			/* Faltou memoria no extract_message */
			if (r < 0)
				fatal();
		}
	}
}
