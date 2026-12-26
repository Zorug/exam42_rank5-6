# mini_serv explicado passo a passo

## A ideia geral

O programa é uma sala de conversa. Aceita vários clientes em `127.0.0.1` e reenvia a cada um o que os outros escrevem. Tem um só processo, e o `select` diz-lhe em que ligação há algo para fazer.

Um **fd** (descritor) é um número que identifica uma ligação aberta. O **id** é o número do cliente (0, 1, 2…). São coisas diferentes.

## 1. Variáveis globais

| Variável | Para que serve |
|---|---|
| `ids[fd]` | id do cliente ligado nesse fd |
| `msgs[fd]` | texto recebido desse cliente que ainda não formou uma linha |
| `max_fd` | maior fd usado, para saber até onde percorrer |
| `next_id` | id do próximo cliente |
| `buf` | onde o `recv` escreve |
| `head` | frases como `client 3: ` |
| `afds` | todos os fd ativos (servidor e clientes) |
| `rfds` | fd com algo para ler |
| `wfds` | fd prontos para receber dados |

Por serem globais, começam todas a zero.

## 2. Funções auxiliares

**`extract_message`** procura o primeiro `\n` no texto guardado.

- Se encontrar, entrega essa linha (com o `\n`) em `msg`, guarda o resto em `buf` e devolve 1.
- Se não houver linha completa, devolve 0.
- Se faltar memória, devolve -1.

**`str_join`** junta o texto novo ao que já estava guardado: reserva memória, copia as duas partes e liberta a antiga. Devolve 0 se faltar memória.

**`fatal`** escreve `Fatal error` no erro padrão (fd 2) e termina.

**`notify`** envia um texto a todos os fd que estejam em `wfds`, exceto ao autor. `MSG_NOSIGNAL` impede que o programa morra com SIGPIPE ao escrever para uma ligação já fechada.

## 3. Arranque do servidor

1. Se não houver exatamente um argumento, escreve o erro e sai com 1.
2. `socket` cria o socket TCP.
3. `bzero` limpa a estrutura do endereço.
4. Preenche o endereço: `2130706433` é `127.0.0.1` escrito como um único número. `htonl` e `htons` põem os bytes na ordem usada pela rede.
5. `bind` associa o socket ao endereço e à porta. `listen` começa a aceitar pedidos de ligação.
6. O socket do servidor entra em `afds`.

## 4. O ciclo principal

```c
rfds = wfds = afds;
select(max_fd + 1, &rfds, &wfds, NULL, NULL);
```

O `select` altera os conjuntos que recebe, por isso trabalha sobre cópias de `afds`. Espera até algum fd estar pronto e deixa em `rfds` e `wfds` apenas os prontos.

Depois, o `for` percorre os fd e trata os que têm algo para ler. Há três casos.

### Caso A: cliente novo (`fd == server`)

1. `accept` cria um fd para o cliente.
2. Atualiza `max_fd`, atribui o id e junta o fd a `afds`.
3. Avisa os outros: `server: client N just arrived`.
4. `break` volta ao `select`, para atualizar os conjuntos.

### Caso B: cliente saiu (`recv` devolve 0 ou menos)

1. Avisa os outros: `server: client N just left`.
2. Liberta o texto guardado e põe o ponteiro a `NULL`, para o próximo cliente que use esse fd.
3. Retira o fd de `afds` e fecha-o.
4. `break` volta ao `select`.

### Caso C: chegaram dados

1. `buf[n] = 0` transforma os bytes recebidos numa string. Por isso o `recv` lê no máximo `sizeof(buf) - 1`.
2. `str_join` junta-os ao que já havia.
3. Enquanto houver linhas completas, envia `client N: ` seguido da linha e liberta a linha.

## 5. Exemplo

O cliente 0 envia `ola\nmu` e, mais tarde, `ndo\n`.

| Momento | O que os outros recebem | O que fica em `msgs` |
|---|---|---|
| Primeiro `recv` | `client 0: ola` | `mu` |
| Segundo `recv` | `client 0: mundo` | vazio |

## 6. Limitações

- Um cliente que não lê a tempo pode perder mensagens, porque não há fila de saída e o resultado do `send` é ignorado.
- O programa usa muito CPU com clientes ligados, porque estão quase sempre prontos para escrita.
- `htonl` e `htons` não estão na lista de funções permitidas do enunciado.
- Não verifica se o fd ultrapassa `FD_SETSIZE`.

## 7. Como testar

```
cc -Wall -Wextra -Werror mini_serv.c -o mini_serv
./mini_serv 8080
```

Noutros dois terminais, corre `nc 127.0.0.1 8080`. Escreve num e vê aparecer no outro. Fecha um com Ctrl+C e confirma o aviso de saída.
