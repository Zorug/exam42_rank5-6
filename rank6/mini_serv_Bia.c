#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <stdlib.h>
#include <stdio.h>

int client_id[20000];
char *client_buffer[20000];
char writer_buffer[20000];
int max_fd = 0;
int next_id = 0;
fd_set read_sockets, write_sockets, active_sockets;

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

void err(char *msg) {
    write(2, msg, strlen(msg));
    exit (1);
}

void broadcast(char *msg, int sender_fd) {
    for (int fd = 0; fd <= max_fd; fd++) {
        if (FD_ISSET(fd, &write_sockets) && fd != sender_fd)
            send(fd, msg, strlen(msg), 0);
    }
}

void remove_client(int fd) {
    sprintf(writer_buffer, "server: client %d just left\n", client_id[fd]);
    broadcast(writer_buffer, fd);
    free(client_buffer[fd]);
    client_buffer[fd] = NULL;
    FD_CLR(fd, &active_sockets);
    close(fd);
}

void process_msg(int fd) {
    char *msg;
    int ret;

    while ((ret = extract_message(&client_buffer[fd], &msg)) == 1) {
        sprintf(writer_buffer, "client %d: ", client_id[fd]);
        broadcast(writer_buffer, fd);
        broadcast(msg, fd);
        free(msg);
    }

    if (ret == -1)
        err("Fatal error\n");
}

int main(int argc, char **argv) {
	int sockfd, connfd;
    socklen_t len;
	struct sockaddr_in servaddr, cli;

    if (argc != 2) {
        err("Wrong number of arguments\n");
    }

	// socket create and verification
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd == -1) {
		err("Fatal error\n");
	}

	bzero(&servaddr, sizeof(servaddr));

	// assign IP, PORT
	servaddr.sin_family = AF_INET;
	servaddr.sin_addr.s_addr = htonl(2130706433); //127.0.0.1
	servaddr.sin_port = htons(atoi(argv[1]));

	// Binding newly created socket to given IP and verification
	if ((bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr))) != 0) {
		err("Fatal error\n");
	}

	if (listen(sockfd, 10) != 0) {
		err("Fatal error\n");
	}

    FD_ZERO(&active_sockets);
    FD_SET(sockfd, &active_sockets);
    max_fd = sockfd;

    while (1) {
        read_sockets = write_sockets = active_sockets;
        if (select(max_fd + 1, &read_sockets, &write_sockets, NULL, NULL) < 0)
            continue;

        for (int fd = 0; fd <= max_fd; fd++) {
            if(!FD_ISSET(fd, &read_sockets))
                continue;

            if (fd == sockfd) {
                len = sizeof(cli);
                connfd = accept(sockfd, (struct sockaddr *)&cli, &len);
                if (connfd < 0) {
                    continue;
                }
                if (connfd > max_fd)
                    max_fd = connfd;

                client_id[connfd] = next_id++;
                client_buffer[connfd] = NULL;
                FD_SET(connfd, &active_sockets);

                sprintf(writer_buffer, "server: client %d just arrived\n", client_id[connfd]);
                broadcast(writer_buffer, connfd);
                break;
            } else {
                char buf[1025];
                int n = recv(fd, buf, 1024, 0);

                if (n <= 0) {
                    remove_client(fd);
                    break;
                }

                buf[n] = '\0';
                client_buffer[fd] = str_join(client_buffer[fd], buf);

                if (client_buffer[fd] == NULL)
                    err("Fatal error\n");

                process_msg(fd);
            }
        }
    }
    return (0);

}
