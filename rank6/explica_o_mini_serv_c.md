# Explicação Passo a Passo — `mini_serv.c`

Este guia explica cada bloco da versão mais curta do `mini_serv.c` (cerca de 85 linhas além de `extract_message` e `str_join` copiadas do `main.c` fornecido).

---

## 1. Bibliotecas (*Headers*)

```c
#include <unistd.h>      // write, close
#include <stdlib.h>      // atoi, exit, malloc, calloc, free
#include <stdio.h>       // sprintf
#include <string.h>      // strlen, memset, strcpy, strcat
#include <sys/socket.h>  // socket, bind, listen, accept, recv, send
#include <sys/select.h>  // select, fd_set, FD_ZERO, FD_SET, FD_CLR, FD_ISSET
#include <netinet/in.h>  // struct sockaddr_in, AF_INET
```

Não incluímos `<arpa/inet.h>` porque não usamos `inet_addr`, `htons` nem `htonl` (essas funções não estão na lista permitida do enunciado).

---

## 2. Variáveis Globais

```c
int     sockfd = -1, max_fd = -1, next_id = 0, ids[FD_SETSIZE];
char    *msgs[FD_SETSIZE], buf[65536], msg[64];
fd_set  afds, rfds, wfds;
```

* **`sockfd`:** o descritor (`fd`) do socket de escuta ("a receção"). Começa em `-1` para sabermos se já foi criado caso ocorra um erro fatal.
* **`max_fd`:** o maior número de `fd` ativo neste momento. O `select()` precisa de `max_fd + 1` como primeiro argumento.
* **`next_id`:** contador lógico dos clientes. Começa em `0` e sobe `+1` a cada nova ligação, sem nunca reutilizar números.
* **`ids[FD_SETSIZE]`:** mapeia cada `fd` do sistema para o `id` lógico do cliente (ex.: se o `fd` `4` for o primeiro cliente, `ids[4] == 0`).
* **`msgs[FD_SETSIZE]`:** buffer de entrada por cliente. Guarda bytes que chegaram sem `\n` até a linha estar completa.
* **`buf[65536]`:** buffer temporário partilhado onde `recv()` coloca os bytes acabados de ler.
* **`msg[64]`:** buffer pequeno para formatar as mensagens do servidor (`just arrived`, `just left` e `client %d: `).
* **`afds`, `rfds`, `wfds`:**
  * `afds` (*active fds*): conjunto mestre com **todos** os `fd`s abertos (o `sockfd` + todos os clientes).
  * `rfds` (*read fds*): cópia de `afds` passada ao `select()` para saber quem tem dados para ler (ou novas ligações).
  * `wfds` (*write fds*): cópia de `afds` passada ao `select()` para saber quem está pronto para receber dados via `send()`.

---

## 3. Função `fatal()`

```c
void    fatal(void)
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
```

Sempre que uma chamada crítica falha (criar socket, `bind`, `listen` ou alocação de memória):
1. Percorre todos os clientes ativos, liberta o buffer `msgs[fd]` e fecha o `fd`.
2. Fecha o `sockfd` se tiver sido aberto.
3. Escreve exatamente `"Fatal error\n"` (12 bytes) no `stderr` (`fd` `2`).
4. Sai com código `1`.

Isto cumpre o requisito de erro do enunciado e evita *leaks* de memória e de descritores.

---

## 4. Funções `extract_message` e `str_join`

São copiadas diretamente do `main.c` fornecido no exame:
* **`str_join(char *buf, char *add)`:** junta os bytes recém-chegados (`add`) ao que já estava guardado (`buf`), liberta o `buf` antigo e devolve o novo ponteiro. Devolve `0` (`NULL`) se `malloc` falhar.
* **`extract_message(char **buf, char **msg)`:** procura o primeiro `\n` em `*buf`:
  * Se encontrar, coloca a linha completa (incluindo o `\n`) em `*msg`, deixa o resto em `*buf` e devolve `1`.
  * Se ainda não houver `\n`, devolve `0`.
  * Se `calloc` falhar, devolve `-1`.

---

## 5. Função `notify(int author, char *str)`

```c
void    notify(int author, char *str)
{
    for (int fd = 0; fd <= max_fd; fd++)
        if (FD_ISSET(fd, &wfds) && fd != author && fd != sockfd)
            send(fd, str, strlen(str), 0);
}
```

Envia uma string `str` para todos os clientes que cumprem três condições:
1. Estão prontos para escrita segundo o `select()` (`FD_ISSET(fd, &wfds)`).
2. Não são o próprio autor da mensagem (`fd != author`).
3. Não são o socket de escuta (`fd != sockfd`).

---

## 6. Função `main()` — Arranque do Servidor

### 6.1. Validar argumentos
```c
if (ac != 2)
    return (write(2, "Wrong number of arguments\n", 26), 1);
```
Se não for passada exatamente 1 porta, escreve a mensagem pedida no `stderr` e termina com código `1`.

### 6.2. Criar o socket e iniciar os conjuntos
```c
if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    fatal();
max_fd = sockfd;
FD_ZERO(&afds);
FD_SET(sockfd, &afds);
```
Cria um socket TCP IPv4 (`AF_INET`, `SOCK_STREAM`), define-o como `max_fd`, limpa `afds` e adiciona `sockfd` ao conjunto mestre.

### 6.3. Configurar `127.0.0.1` e a porta sem `htonl`/`htons`
```c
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
```
* Como `a` foi zerada com `memset`, `ip[1]` e `ip[2]` já são `0`, formando `127.0.0.1`.
* `p[0]` e `p[1]` gravam a porta de 16 bits em *network byte order* (*big-endian*): primeiro o byte mais significativo (`port >> 8`), depois o menos significativo (`port & 255`).

### 6.4. `bind()` e `listen()`
```c
if (bind(sockfd, (struct sockaddr *)&a, sizeof(a)) < 0
    || listen(sockfd, 128) < 0)
    fatal();
```
Associa o socket ao endereço `127.0.0.1:porta` e coloca-o em escuta com fila até `128` ligações pendentes.

---

## 7. O Ciclo Principal (`while (1)`)

### 7.1. Chamar `select()`
```c
rfds = wfds = afds;
if (select(max_fd + 1, &rfds, &wfds, NULL, NULL) < 0)
    continue;
```
Como o `select()` **modifica** os conjuntos que recebe, copiamos `afds` para `rfds` e `wfds` antes de cada chamada. Quando o `select()` retorna, apenas os `fd`s prontos ficam marcados.

### 7.2. Percorrer os `fd`s prontos para leitura
```c
for (int fd = 0; fd <= max_fd; fd++)
{
    if (!FD_ISSET(fd, &rfds))
        continue;
```
Ignoramos qualquer `fd` que não tenha sido assinalado como pronto para leitura.

### 7.3. Caso A: Novo cliente (`fd == sockfd`)
```c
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
```
1. `accept()` devolve o novo descritor `cfd`.
2. Atualiza `max_fd` se necessário.
3. Atribui o próximo `id` sequencial e adiciona `cfd` a `afds`.
4. Avisa todos os clientes **já ligados** com `server: client %d just arrived\n`.
5. Faz `break` para voltar ao `select()` e atualizar `rfds`/`wfds` na próxima iteração.

### 7.4. Caso B: Cliente desconectou (`recv <= 0`)
```c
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
```
* Se `recv()` devolver `0` (cliente fechou a ligação) ou erro (`< 0`), formata e envia `server: client %d just left\n` aos restantes.
* Liberta `msgs[fd]` e põe o ponteiro a `NULL` (evita *double free* e lixo se o mesmo `fd` for reutilizado depois).
* Remove `fd` de `afds`, fecha-o e faz `break` para voltar ao `select()`.

### 7.5. Caso C: Mensagem recebida (`n > 0`)
```c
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
```
1. Termina `buf` com `\0` (por isso lemos no máximo `sizeof(buf) - 1`).
2. Acumula os bytes recebidos em `msgs[fd]` com `str_join`.
3. Enquanto `extract_message` encontrar um `\n`:
   * Envia o prefixo `client %d: ` a todos os outros clientes.
   * Envia a linha completa (com o `\n` no fim).
   * Liberta `line` imediatamente.
4. O que sobrar sem `\n` fica guardado em `msgs[fd]` à espera da próxima leitura.

---

## 8. Como memorizar rapidamente no exame

1. **Globais:** `sockfd`, `max_fd`, `next_id`, `ids`, `msgs`, `buf`, `msg`, `afds`, `rfds`, `wfds`.
2. **Copiar do `main.c`:** `extract_message` e `str_join` (sem alterar).
3. **2 funções curtas:** `fatal()` (limpa e sai) e `notify()` (envia a quem está em `wfds`).
4. **`main()`:** valida `ac`, abre socket em `127.0.0.1:porta`, entra no `while(1)` com `select()` e trata os **3 casos**: `accept`, `recv <= 0` e `extract_message`.