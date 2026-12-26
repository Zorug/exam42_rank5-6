#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>

int ids[FD_SETSIZE], max_fd, next_id;
char *msgs[FD_SETSIZE], buf[4096], head[64];
fd_set afds, rfds, wfds;

int extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int	i;

	*msg = 0;
	if (*buf == 0)
		return (0);
	i = 0;
	while ((*buf)[i])
	{
		if ((*buf)[i] == '\n')
		{
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (newbuf == 0)
				return (-1);
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf;
			(*msg)[i + 1] = 0;
			*buf = newbuf;
			return (1);
		}
		i++;
	}
	return (0);
}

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

void fatal(void)
{
	write(2, "Fatal error\n", 12);
	exit(1);
}

void notify(int author, char *s)
{
	for (int fd = 0; fd <= max_fd; fd++)
		if (FD_ISSET(fd, &wfds) && fd != author)
			send(fd, s, strlen(s), MSG_NOSIGNAL);
}

int main(int ac, char **av)
{
	struct sockaddr_in a;

	if (ac != 2)
	{
		write(2, "Wrong number of arguments\n", 26);
		return (1);
	}
	int server = socket(AF_INET, SOCK_STREAM, 0);
	if (server < 0)
		fatal();
	bzero(&a, sizeof(a));
	a.sin_family = AF_INET;
	a.sin_addr.s_addr = htonl(2130706433);
	a.sin_port = htons(atoi(av[1]));
	if (bind(server, (struct sockaddr *)&a, sizeof(a)) || listen(server, 128))
		fatal();
	max_fd = server;
	FD_SET(server, &afds);
	while (1)
	{
		rfds = wfds = afds;
		if (select(max_fd + 1, &rfds, &wfds, NULL, NULL) < 0)
			continue;
		for (int fd = 0; fd <= max_fd; fd++)
		{
			if (!FD_ISSET(fd, &rfds))
				continue;
			if (fd == server)
			{
				int c = accept(server, NULL, NULL);
				if (c < 0)
					continue;
				if (c > max_fd)
					max_fd = c;
				ids[c] = next_id++;
				FD_SET(c, &afds);
				sprintf(head, "server: client %d just arrived\n", ids[c]);
				notify(c, head);
				break;
			}
			int n = recv(fd, buf, sizeof(buf) - 1, 0);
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
			buf[n] = 0;
			msgs[fd] = str_join(msgs[fd], buf);
			if (!msgs[fd])
				fatal();
			char *line;
			int r;
			while ((r = extract_message(&msgs[fd], &line)) == 1)
			{
				sprintf(head, "client %d: ", ids[fd]);
				notify(fd, head);
				notify(fd, line);
				free(line);
			}
			if (r < 0)
				fatal();
		}
	}
}
