#define _CRT_SECURE_NO_WARNINGS
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <wchar.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

typedef struct LivroNo {
    char titulo[150];
    char imagemUrl[800];
    char linkDestino[250];
    char categoria[60];
    struct LivroNo* esquerda;
    struct LivroNo* direita;
} LivroNo;

LivroNo* criarNo(const char* titulo, const char* imagemUrl, const char* linkDestino, const char* categoria) {
    LivroNo* novoNo = (LivroNo*)malloc(sizeof(LivroNo));

    if (novoNo == NULL) {
        printf("Erro de alocacao de memoria!\n");
        exit(1);
    }

    snprintf(novoNo->titulo, sizeof(novoNo->titulo), "%s", titulo);
    snprintf(novoNo->imagemUrl, sizeof(novoNo->imagemUrl), "%s", imagemUrl);
    snprintf(novoNo->linkDestino, sizeof(novoNo->linkDestino), "%s", linkDestino);
    snprintf(novoNo->categoria, sizeof(novoNo->categoria), "%s", categoria);

    novoNo->esquerda = NULL;
    novoNo->direita = NULL;

    return novoNo;
}

LivroNo* inserir(LivroNo* raiz, LivroNo* novoNo) {
    if (raiz == NULL) {
        return novoNo;
    }

    if (strcmp(novoNo->titulo, raiz->titulo) < 0) {
        raiz->esquerda = inserir(raiz->esquerda, novoNo);
    } else if (strcmp(novoNo->titulo, raiz->titulo) > 0) {
        raiz->direita = inserir(raiz->direita, novoNo);
    } else {
        free(novoNo);
    }

    return raiz;
}

int contemTexto(const char* texto, const char* busca) {
    size_t tamanhoTexto = strlen(texto);
    size_t tamanhoBusca = strlen(busca);
    size_t i;
    size_t j;

    if (tamanhoBusca == 0) {
        return 1;
    }

    if (tamanhoBusca > tamanhoTexto) {
        return 0;
    }

    for (i = 0; i <= tamanhoTexto - tamanhoBusca; i++) {
        for (j = 0; j < tamanhoBusca; j++) {
            unsigned char a = (unsigned char)texto[i + j];
            unsigned char b = (unsigned char)busca[j];

            if (tolower(a) != tolower(b)) {
                break;
            }
        }

        if (j == tamanhoBusca) {
            return 1;
        }
    }

    return 0;
}

void decodificarUrl(char* texto) {
    char* origem = texto;
    char* destino = texto;
    char codigo[3] = {0};

    while (*origem != '\0') {
        if (*origem == '+') {
            *destino = ' ';
        } else if (*origem == '%' && isxdigit((unsigned char)origem[1]) && isxdigit((unsigned char)origem[2])) {
            codigo[0] = origem[1];
            codigo[1] = origem[2];
            *destino = (char)strtol(codigo, NULL, 16);
            origem += 2;
        } else {
            *destino = *origem;
        }

        origem++;
        destino++;
    }

    *destino = '\0';
}

void extrairBusca(const char* requisicao, char* busca, size_t tamanhoBusca) {
    const char* inicio = strstr(requisicao, "GET /?");
    const char* parametro;
    const char* fim;
    size_t tamanho;

    busca[0] = '\0';

    if (inicio == NULL) {
        inicio = strstr(requisicao, "GET /index.html?");
    }

    if (inicio == NULL) {
        return;
    }

    parametro = strstr(inicio, "busca=");

    if (parametro == NULL) {
        return;
    }

    parametro += strlen("busca=");
    fim = strpbrk(parametro, " &");

    if (fim == NULL) {
        fim = parametro + strlen(parametro);
    }

    tamanho = (size_t)(fim - parametro);

    if (tamanho >= tamanhoBusca) {
        tamanho = tamanhoBusca - 1;
    }

    memcpy(busca, parametro, tamanho);
    busca[tamanho] = '\0';
    decodificarUrl(busca);
}

void renderizarLivrosHTML(LivroNo* raiz, FILE* html, const char* categoriaFiltro, const char* busca) {
    if (raiz == NULL) {
        return;
    }

    renderizarLivrosHTML(raiz->esquerda, html, categoriaFiltro, busca);

    if (strcmp(raiz->categoria, categoriaFiltro) == 0 && contemTexto(raiz->titulo, busca)) {
        fprintf(html, "      <article class=\"livro\">\n");
        if (strcmp(raiz->linkDestino, "#") == 0) {
            fprintf(html, "        <a href=\"#\" class=\"pagina-indisponivel\">\n");
        } else {
            fprintf(html, "        <a href=\"%s\">\n", raiz->linkDestino);
        }
        fprintf(html, "          <img src=\"%s\" alt=\"Capa do livro %s\">\n", raiz->imagemUrl, raiz->titulo);
        fprintf(html, "        </a>\n");
        fprintf(html, "        <h3>%s</h3>\n", raiz->titulo);
        fprintf(html, "      </article>\n");
    }

    renderizarLivrosHTML(raiz->direita, html, categoriaFiltro, busca);
}

void renderizarSecao(LivroNo* raiz, FILE* html, const char* titulo, const char* categoria, const char* busca) {
    fprintf(html, "  <section class=\"conteudo\">\n");
    fprintf(html, "    <h2>%s</h2>\n", titulo);
    fprintf(html, "    <div class=\"grade-livros\">\n");
    renderizarLivrosHTML(raiz, html, categoria, busca);
    fprintf(html, "    </div>\n");
    fprintf(html, "  </section>\n\n");
}

void gerarInterfaceHTML(LivroNo* raiz, const char* nomeArquivo, const char* busca) {
    FILE* html = fopen(nomeArquivo, "w");

    if (html == NULL) {
        printf("Erro ao criar o arquivo HTML de saida.\n");
        return;
    }

    fprintf(html, "<!DOCTYPE html>\n");
    fprintf(html, "<html lang=\"pt-BR\">\n");
    fprintf(html, "<head>\n");
    fprintf(html, "  <meta charset=\"UTF-8\">\n");
    fprintf(html, "  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n");
    fprintf(html, "  <link rel=\"stylesheet\" href=\"CSS/style.css\">\n");
    fprintf(html, "  <title>Biblioteca</title>\n");
    fprintf(html, "</head>\n");
    fprintf(html, "<body>\n");
    fprintf(html, "  <header class=\"cabecalho\">\n");
    fprintf(html, "    <h1>Biblioteca</h1>\n");
    fprintf(html, "    <form method=\"get\" action=\"index.html\">\n");
    fprintf(html, "      <input type=\"search\" id=\"titulo\" name=\"busca\" value=\"%s\" placeholder=\"Buscar livro...\">\n", busca);
    fprintf(html, "      <button type=\"submit\">Buscar</button>\n");
    fprintf(html, "    </form>\n");
    fprintf(html, "  </header>\n\n");
    fprintf(html, "  <main>\n");

    renderizarSecao(raiz, html, "Livros de Terror", "Terror", busca);
    renderizarSecao(raiz, html, "Comedia", "Comedia", busca);
    renderizarSecao(raiz, html, "Ficcao Cientifica", "Ficcao Cientifica", busca);
    renderizarSecao(raiz, html, "Romance", "Romance", busca);
    renderizarSecao(raiz, html, "Quadrinhos", "Quadrinhos", busca);

    fprintf(html, "  </main>\n");
    fprintf(html, "  <script src=\"script.js\"></script>\n");
    fprintf(html, "</body>\n");
    fprintf(html, "</html>\n");

    fclose(html);
}

void enviarTexto(SOCKET cliente, const char* texto) {
    send(cliente, texto, (int)strlen(texto), 0);
}

void extrairCaminho(const char* requisicao, char* caminho, size_t tamanhoCaminho) {
    const char* inicio = strstr(requisicao, "GET ");
    const char* fim;
    size_t tamanho;

    caminho[0] = '\0';

    if (inicio == NULL) {
        return;
    }

    inicio += strlen("GET ");

    if (*inicio == '/') {
        inicio++;
    }

    fim = strpbrk(inicio, " ?");

    if (fim == NULL) {
        return;
    }

    tamanho = (size_t)(fim - inicio);

    if (tamanho >= tamanhoCaminho) {
        tamanho = tamanhoCaminho - 1;
    }

    memcpy(caminho, inicio, tamanho);
    caminho[tamanho] = '\0';
    decodificarUrl(caminho);
}

int caminhoPermitido(const char* caminho) {
    return strstr(caminho, "..") == NULL &&
        strchr(caminho, '/') == NULL &&
        strchr(caminho, '\\') == NULL;
}

FILE* abrirArquivoUtf8(const char* caminho) {
    wchar_t caminhoWide[512];
    int convertido = MultiByteToWideChar(CP_UTF8, 0, caminho, -1, caminhoWide, (int)(sizeof(caminhoWide) / sizeof(caminhoWide[0])));

    if (convertido == 0) {
        return fopen(caminho, "rb");
    }

    return _wfopen(caminhoWide, L"rb");
}

void enviarArquivo(SOCKET cliente, const char* caminho, const char* tipoConteudo) {
    FILE* arquivo = abrirArquivoUtf8(caminho);
    char buffer[4096];
    char cabecalho[256];
    size_t lidos;
    long tamanhoArquivo;

    if (arquivo == NULL) {
        const char* mensagem = "Arquivo nao encontrado.";
        sprintf(cabecalho,
            "HTTP/1.1 404 Not Found\r\n"
            "Content-Type: text/plain; charset=UTF-8\r\n"
            "Content-Length: %u\r\n"
            "Connection: close\r\n"
            "\r\n",
            (unsigned int)strlen(mensagem));
        enviarTexto(cliente, cabecalho);
        enviarTexto(cliente, mensagem);
        return;
    }

    fseek(arquivo, 0, SEEK_END);
    tamanhoArquivo = ftell(arquivo);
    rewind(arquivo);

    sprintf(cabecalho,
        "HTTP/1.1 200 OK\r\n"
        "%s\r\n"
        "Content-Length: %ld\r\n"
        "Connection: close\r\n"
        "\r\n",
        tipoConteudo,
        tamanhoArquivo);
    enviarTexto(cliente, cabecalho);

    while ((lidos = fread(buffer, 1, sizeof(buffer), arquivo)) > 0) {
        send(cliente, buffer, (int)lidos, 0);
    }

    fclose(arquivo);
}

void atenderCliente(SOCKET cliente, LivroNo* raiz) {
    char requisicao[4096];
    char busca[120];
    char caminho[512];
    int recebidos = recv(cliente, requisicao, sizeof(requisicao) - 1, 0);

    if (recebidos <= 0) {
        closesocket(cliente);
        return;
    }

    requisicao[recebidos] = '\0';
    extrairCaminho(requisicao, caminho, sizeof(caminho));

    if (strncmp(requisicao, "GET /CSS/style.css", 18) == 0) {
        enviarArquivo(cliente, "CSS/style.css", "Content-Type: text/css; charset=UTF-8");
    } else if (strcmp(caminho, "script.js") == 0) {
        enviarArquivo(cliente, "script.js", "Content-Type: application/javascript; charset=UTF-8");
    } else if (strstr(caminho, ".html") != NULL && strcmp(caminho, "index.html") != 0 && caminhoPermitido(caminho)) {
        enviarArquivo(cliente, caminho, "Content-Type: text/html; charset=UTF-8");
    } else {
        extrairBusca(requisicao, busca, sizeof(busca));
        gerarInterfaceHTML(raiz, "index.html", busca);
        enviarArquivo(cliente, "index.html", "Content-Type: text/html; charset=UTF-8");
    }

    shutdown(cliente, SD_SEND);
    closesocket(cliente);
}

void iniciarServidor(LivroNo* raiz) {
    WSADATA wsa;
    SOCKET servidor;
    struct sockaddr_in endereco;

    setbuf(stdout, NULL);

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Erro ao iniciar o Winsock: %d.\n", WSAGetLastError());
        return;
    }

    servidor = socket(AF_INET, SOCK_STREAM, 0);

    if (servidor == INVALID_SOCKET) {
        printf("Erro ao criar o socket: %d.\n", WSAGetLastError());
        WSACleanup();
        return;
    }

    memset(&endereco, 0, sizeof(endereco));
    endereco.sin_family = AF_INET;
    endereco.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    endereco.sin_port = htons(8080);

    if (bind(servidor, (struct sockaddr*)&endereco, sizeof(endereco)) == SOCKET_ERROR) {
        printf("Erro ao usar a porta 8080: %d. Ela pode ja estar ocupada.\n", WSAGetLastError());
        closesocket(servidor);
        WSACleanup();
        return;
    }

    if (listen(servidor, 10) == SOCKET_ERROR) {
        printf("Erro ao iniciar a escuta do servidor: %d.\n", WSAGetLastError());
        closesocket(servidor);
        WSACleanup();
        return;
    }

    gerarInterfaceHTML(raiz, "index.html", "");
    printf("Servidor iniciado: http://localhost:8080\n");
    printf("Pressione Ctrl+C para parar.\n");

    while (1) {
        SOCKET cliente = accept(servidor, NULL, NULL);

        if (cliente != INVALID_SOCKET) {
            atenderCliente(cliente, raiz);
        }
    }
}

void liberarArvore(LivroNo* raiz) {
    if (raiz == NULL) {
        return;
    }

    liberarArvore(raiz->esquerda);
    liberarArvore(raiz->direita);
    free(raiz);
}

int main(void) {
    LivroNo* raiz = NULL;

    raiz = inserir(raiz, criarNo("Dracula", "https://encrypted-tbn0.gstatic.com/images?q=tbn:ANd9GcT6Tr21NCsxE6hDGiHV84Mo3X1C7423KMaQ4A&s", "Drácula de Bram Stocker.html", "Terror"));
    raiz = inserir(raiz, criarNo("O Misterio da Casa", "https://m.media-amazon.com/images/I/71S2Ow4tKRL._AC_UF1000,1000_QL80_.jpg", "#", "Terror"));
    raiz = inserir(raiz, criarNo("Exorcista", "https://encrypted-tbn0.gstatic.com/images?q=tbn:ANd9GcRAIoMwt-4berG4sDHRs8X3_I4DFPhBvuR3uA&s", "#", "Terror"));
    raiz = inserir(raiz, criarNo("It a coisa", "https://images-ext-1.discordapp.net/external/JMSJ-oNv23wDQ_ySa_gacPmmxCkX6C8GKVmchkHOvYg/%3Fq%3Dtbn%3AANd9GcTc02bi0j0MkAAVldOJgZJJF3SOy_-UASki_w%26s/https/encrypted-tbn0.gstatic.com/images?format=webp", "#", "Terror"));
    raiz = inserir(raiz, criarNo("Trilogia Alien", "https://cdn.dooca.store/81243/products/lqnkpalii6x5skwi0talbghumdifyhrfztdj.png", "#", "Terror"));

    raiz = inserir(raiz, criarNo("Coletania Mad", "https://foradoplastico.com.br/wp-content/uploads/2026/03/MAD_Fanta-copiar.webp", "Coletania MAD.html", "Comedia"));
    raiz = inserir(raiz, criarNo("Irmao do Jorel livro Fenomenal", "https://images-na.ssl-images-amazon.com/images/I/91oZFGIk13S._AC_UL375_SR375,375_.jpg", "#", "Comedia"));
    raiz = inserir(raiz, criarNo("Era Uma Vez Dom Quixote", "https://globaleditora.com.br/capas/400/2652.jpg", "#", "Comedia"));
    raiz = inserir(raiz, criarNo("Trilogia Scott Pilgrim", "https://down-br.img.susercontent.com/file/3450d3123593adb5966a68c3f64410bb", "#", "Comedia"));
    raiz = inserir(raiz, criarNo("Colecao de diario de um banana", "https://http2.mlstatic.com/D_NQ_NP_724800-MLA81738848103_012025-O.webp", "#", "Comedia"));

    raiz = inserir(raiz, criarNo("Trilogia Metro", "https://encrypted-tbn0.gstatic.com/images?q=tbn:ANd9GcSVv0BFrcUmw5BHg2ZbUujNKP1jFY9N2wuwjQ&s", "Triologia Metro.html", "Ficcao Cientifica"));
    raiz = inserir(raiz, criarNo("Star Wars O Imperio", "https://d14d9vp3wdof84.cloudfront.net/image/589816272436/image_a74tesma6p525bm8jpp4rjn60m/-S897-FWEBP", "#", "Ficcao Cientifica"));
    raiz = inserir(raiz, criarNo("Godzilla O Maior Da Historia", "https://m.media-amazon.com/images/I/81NnFIBSWBL._AC_UF1000,1000_QL80_.jpg", "#", "Ficcao Cientifica"));
    raiz = inserir(raiz, criarNo("Jurassic Park trilogia", "https://m.media-amazon.com/images/I/51Pkcv-oVkL.jpg", "#", "Ficcao Cientifica"));
    raiz = inserir(raiz, criarNo("Duna", "https://rollingstone.com.br/wp-content/uploads/2024/02/81zn7udgrul_sl1500.jpg", "#", "Ficcao Cientifica"));

    raiz = inserir(raiz, criarNo("Como eu era antes de voce", "https://static.stealthelook.com.br/wp-content/uploads/2024/03/livros-de-romance-como-eu-era-antes-de-voce-20240326165339.jpg", "Como Eu Era Antes De Você.html", "Romance"));
    raiz = inserir(raiz, criarNo("Romeu e Julieta", "https://livrarialoyola.fbitsstatic.net/img/p/romeu-e-julieta-edicao-de-luxo-364729/559518.jpg", "#", "Romance"));
    raiz = inserir(raiz, criarNo("A Culpa E Das Estrelas", "https://encrypted-tbn0.gstatic.com/images?q=tbn:ANd9GcR-cH3SYQubP7mG4d9hPaPvU6roXz-yCszU3w&s", "#", "Romance"));
    raiz = inserir(raiz, criarNo("Colecao Crepusculo", "https://static.wixstatic.com/media/ab529c_4730d1231b3e4606908b25a15427d378~mv2.jpg", "#", "Romance"));
    raiz = inserir(raiz, criarNo("A Bela e a Fera", "https://m.media-amazon.com/images/I/81RY8qJVwIL.jpg", "#", "Romance"));

    raiz = inserir(raiz, criarNo("Homem Aranha Historia De Vida", "https://d14d9vp3wdof84.cloudfront.net/image/589816272436/image_0inmlbfcih0ed3v14d6f27nf1i/-S897-FWEBP", "Homem-Aranha História de Vida.html", "Quadrinhos"));
    raiz = inserir(raiz, criarNo("Invencivel Guerra viltrumita hq", "https://d14d9vp3wdof84.cloudfront.net/image/589816272436/image_d1qdprjhuh2btf80c2rlq3o13e/-S265-FWEBP", "#", "Quadrinhos"));
    raiz = inserir(raiz, criarNo("Batman A Piada Mortal", "https://rika.vtexassets.com/arquivos/ids/219828-800-auto?v=635316153738700000&width=800&height=auto&aspect=true", "#", "Quadrinhos"));
    raiz = inserir(raiz, criarNo("The Walking Dead", "https://encrypted-tbn0.gstatic.com/images?q=tbn:ANd9GcTH9hh3ZGgLoYqyW_lF7Xr1_Ehpnzttgcj5tg&s", "#", "Quadrinhos"));
    raiz = inserir(raiz, criarNo("Assassin's Creed The Fall", "https://www.accesstheanimus.com/ComicBooks/The%20Fall/3.jpg", "#", "Quadrinhos"));

    iniciarServidor(raiz);
    liberarArvore(raiz);

    return 0;
}
