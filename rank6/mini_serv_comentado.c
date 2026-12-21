/* --- Bibliotecas (Headers) --- */
#include <stdio.h>      // fprintf, printf e stderr (ATENÇÃO: veja nota abaixo sobre funções permitidas)
#include <stdlib.h>     // atoi (converter texto para int) e exit (encerrar o programa)
#include <string.h>     // funções de manipulação de strings/memória (ex.: memset, strlen)
#include <unistd.h>     // close (fechar descritores de arquivo) e write
#include <sys/socket.h> // socket, bind, listen e struct sockaddr
#include <netinet/in.h> // struct sockaddr_in e htons (endereço e porta IPv4)
#include <arpa/inet.h>  // inet_addr (converter texto IP para binário)

int main(int argc, char *argv[])
{
    /*
     * PASSO 1: Validar os argumentos da linha de comando.
     * argv[0] é o nome do programa (ex.: "./mini_serv").
     * argv[1] deve ser a porta (ex.: "8080").
     * Por isso, argc precisa ser exatamente 2.
     */
    if (argc != 2)
    {
        fprintf(stderr, "Wrong number of arguments\n");
        exit(1);
    }

    /*
     * PASSO 2: Converter a porta de string para número inteiro.
     * Exemplo: "8080" -> 8080.
     */
    int port = atoi(argv[1]);

    /*
     * PASSO 3: Criar o socket de escuta ("a recepção" do servidor).
     * - AF_INET     : família de endereços IPv4 (ex.: 127.0.0.1).
     * - SOCK_STREAM : tipo TCP (fluxo contínuo e confiável de bytes).
     * - 0           : protocolo padrão para essa combinação (TCP).
     * Em caso de sucesso, devolve um número inteiro não negativo (o fd).
     * Em caso de erro, devolve -1 (< 0).
     */
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
    {
        fprintf(stderr, "Fatal error\n");
        exit(1);
    }

    /*
     * PASSO 4: Configurar a estrutura de endereço IP + porta.
     * struct sockaddr_in guarda um endereço específico de IPv4.
     * (Boa prática: zerar a struct com bzero/memset antes de preencher.)
     */
    struct sockaddr_in address;

    // Define que o endereço é IPv4 (mesma família usada em socket()).
    address.sin_family = AF_INET;

    /*
     * Define a porta em "network byte order" (big-endian).
     * htons = "host to network short" (converte um número de 16 bits
     * da ordem de bytes do seu computador para o padrão da rede).
     */
    address.sin_port = htons(port);

    /*
     * Define o IP como 127.0.0.1 (localhost / loopback).
     * inet_addr converte a string IPv4 para um número de 32 bits
     * já em network byte order.
     */
    address.sin_addr.s_addr = inet_addr("127.0.0.1");

    /*
     * PASSO 5: Ligar (bind) o socket ao IP 127.0.0.1 e à porta escolhida.
     * A função bind() é genérica e espera um ponteiro para (struct sockaddr *),
     * por isso fazemos o cast de (&address). sizeof(address) diz o tamanho da struct.
     * Se a porta já estiver em uso ou não puder ser vinculada, devolve < 0.
     */
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0)
    {
        fprintf(stderr, "Fatal error\n");
        exit(1);
    }

    /*
     * PASSO 6: Colocar o socket em modo de escuta passiva.
     * A partir daqui o sistema operativo passa a aceitar pedidos de conexão
     * TCP nessa porta e os coloca em uma fila de espera até chamarmos accept().
     * O segundo argumento (10) é o backlog: tamanho máximo da fila de conexões pendentes.
     */
    if (listen(server_fd, 10) < 0)
    {
        fprintf(stderr, "Fatal error\n");
        exit(1);
    }

    /*
     * PASSO 7: Teste rápido e encerramento.
     * Confirma que socket -> bind -> listen funcionaram sem erro.
     * Em seguida, fecha o fd do servidor para não vazar descritores
     * e encerra o programa com status 0 (sucesso).
     * (Na versão final do exame, é aqui que entra o loop while(1) com select().)
     */
    printf("ready\n");
    close(server_fd);
    return (0);
}