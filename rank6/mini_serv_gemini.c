#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>

int		sockfd = -1, max_fd = -1, next_id = 0, ids[FD_SETSIZE];
char	*msgs[FD_SETSIZE], buf[65536], msg[64];
fd_set	afds, rfds, wfds;

void	fatal(void)
{
	for (int fd = 0; fd <= max_fd; fd++)
		if (fd != sockfd && FD_ISSET(fd, &afds))
		{
			free(msgs[fd]);
			close(fd);
		}
	if (sockfd >= 0)
		close(sockfd);
	write(2, "Fatal error\n", 12);
	exit(1);
}

/* --- copiar extract_message e str_join do main.c fornecido --- */

void	notify(int author, char *str)
{
	for (int fd = 0; fd <= max_fd; fd++)
		if (FD_ISSET(fd, &wfds) && fd != author && fd != sockfd)
			send(fd, str, strlen(str), 0);
}

int	main(int ac, char **av)
{
	if (ac != 2)
		return (write(2, "Wrong number of arguments\n", 26), 1);
	if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
		fatal();
	max_fd = sockfd;
	FD_ZERO(&afds);
	FD_SET(sockfd, &afds);
	struct sockaddr_in a;
	memset(&a, 0, sizeof(a));
	a.sin_family = AF_INET;
	unsigned char *ip = (unsigned char *)&a.sin_addr.s_addr;
	unsigned char *p = (unsigned char *)&a.sin_port;
	unsigned short port = (unsigned short)atoi(av[1]);
	ip[0] = 127;
	ip[3] = 1;
	p[0] = (unsigned char)(port >> 8);
	p[1] = (unsigned char)(port & 255);
	if (bind(sockfd, (struct sockaddr *)&a, sizeof(a)) < 0
		|| listen(sockfd, 128) < 0)
		fatal();
	while (1)
	{
		rfds = wfds = afds;
		if (select(max_fd + 1, &rfds, &wfds, NULL, NULL) < 0)
			continue;
		for (int fd = 0; fd <= max_fd; fd++)
		{
			if (!FD_ISSET(fd, &rfds))
				continue;
			if (fd == sockfd)
			{
				int cfd = accept(sockfd, NULL, NULL);
				if (cfd >= 0 && cfd < FD_SETSIZE)
				{
					if (cfd > max_fd)
						max_fd = cfd;
					ids[cfd] = next_id++;
					FD_SET(cfd, &afds);
					sprintf(msg, "server: client %d just arrived\n", ids[cfd]);
					notify(cfd, msg);
				}
				else if (cfd >= 0)
					close(cfd);
				break;
			}
			ssize_t n = recv(fd, buf, sizeof(buf) - 1, 0);
			if (n <= 0)
			{
				sprintf(msg, "server: client %d just left\n", ids[fd]);
				notify(fd, msg);
				free(msgs[fd]);
				msgs[fd] = NULL;
				FD_CLR(fd, &afds);
				close(fd);
				break;
			}
			buf[n] = 0;
			char *tmp = str_join(msgs[fd], buf);
			if (!tmp)
				fatal();
			msgs[fd] = tmp;
			char *line = NULL;
			int r;
			while ((r = extract_message(&msgs[fd], &line)) == 1)
			{
				sprintf(msg, "client %d: ", ids[fd]);
				notify(fd, msg);
				notify(fd, line);
				free(line);
			}
			if (r < 0)
				fatal();
		}
	}
}