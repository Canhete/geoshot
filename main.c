// ##########################################################################################################################
//      --- BIBLIOTECAS ---
// ##########################################################################################################################
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <libexif/exif-data.h>
#include <libexif/exif-tag.h>
#include <unistd.h>
#include <getopt.h>
#include <dirent.h>

// ##########################################################################################################################
//      --- CONFIG APP ---
// ##########################################################################################################################
#define EXTENSAO_FOTO ".jpeg" // Aceita fotos .jpeg
#define EXTENSAO_FOTO_ALT ".jpg" // Alternativamente também suporta .jpg, pois são o mesmo tipo, só muda o tamanho da extensão
#define TAMANHO_NOME_ARQ 256 // Tamanho máximo de nome de arquivo são 255 caracteres + 1 caractere '\0'
#define BUFFER_SIZE 512 // Tamanho do buffer de leitura
#define DIR_SIZE 1024 // Tamanho máximo do diretório
#define VERMELHO "\x1b[31m" // Cor vermelha
#define VERDE "\x1b[32m" // Cor verde
#define RESET "\x1b[0m" // Cor padrão

// Struct para armazenar coordenadas geográficas
typedef struct {
    double graus;
    double minutos;
    double segundos;
    char referencial; // Norte: 'N', Sul: 'S', Leste: 'E', Oeste: 'W'
} Coordenadas;

// Struct que armazena os dados Exif de um arquivo
typedef struct {
    char data[20]; // Data em que foto foi tirada
    Coordenadas latitude;
    Coordenadas longitude;
    int valido; // Indica que os dados obtidos estão todos válidos e completos
} DadosExif;

// Struct que armazena o arquivo e seus metadados
typedef struct {
    int id; // Para manter a relação de ordem
    char nome[TAMANHO_NOME_ARQ]; // Nome do arquivo
    DadosExif dados; // Seus dados exif
} Arquivo;

// ##########################################################################################################################
//      --- LISTA ---
// ##########################################################################################################################
// Struct do nó da lista
typedef struct No {
    Arquivo dados;
    struct No *proximo;
} No;

// Struct da lista propriamente dita
typedef struct {
    No *inicio; // Head da lista
    No *fim; // Tail da lista
    int tamanho; // Tamanho atual da lista
} Lista;

// Inicializa lista
void inicializarLista(Lista *lista) {
    lista->inicio = NULL;
    lista->fim = NULL;
    lista->tamanho = 0;
}

// Inserir no final da lista
int inserirNoFinal(Lista *lista, Arquivo *arq) {
    No *novo = malloc(sizeof(No)); // Como é uma estrutura dinâmica, aloca-se memória para nó
    if (novo == NULL) {
        perror("Erro ao alocar nó");
        return 0;
    }

    novo->dados = *arq; // Copia struct
    novo->proximo = NULL; // Próximo sempre é null quansdo se insere no final

    // Se está vazia, é primeira entrada
    if (lista->fim == NULL) {
        lista->inicio = novo;
        lista->fim = novo;
    } else { // Se não adiciona ao fim o nó
        lista->fim->proximo = novo;
        lista->fim = novo;
    }

    lista->tamanho++;
    return 1;
}

// Libera todos os nós da lista
void liberarLista(Lista *lista) {
    No *atual = lista->inicio;

    // Percorre a lista inteira liberando cada nó
    while (atual != NULL) {
        No *proximo = atual->proximo;
        free(atual);
        atual = proximo;
    }

    // Remove a referência que a lista tem de inicio e fim e restaura tamanho a 0
    lista->inicio = NULL;
    lista->fim = NULL;
    lista->tamanho = 0;
}

// Merge sort, divide a lista em duas metades usando o algoritmo do ponteiro lento e rápido
void dividirLista(No *inicio, No **esquerda, No **direita) {
    No *lento = inicio;
    No *rapido = inicio->proximo;

    // Quando o rápido chega ao fim, é garantido que o lento está no meio da lista
    while (rapido != NULL && rapido->proximo != NULL) {
        lento = lento->proximo; // Lento anda 1 casa
        rapido = rapido->proximo->proximo; // Rápido pula 2 casas
    }

    // Salva nós da esquerda e direita
    *esquerda = inicio;
    *direita = lento->proximo;
    lento->proximo = NULL; // Corta a lista na metade
}

// Merge das duas sublistas ordenadas
No *mesclarOrdenado(No *a, No *b) {
    if (a == NULL) return b;
    if (b == NULL) return a;

    No *resultado;

    // Ordena por data, por isso compara-se a string de data
    if (strcmp(a->dados.dados.data, b->dados.dados.data) <= 0) {
        resultado = a;
        resultado->proximo = mesclarOrdenado(a->proximo, b); // Chamada recursiva para o próximo nó
    } else {
        resultado = b;
        resultado->proximo = mesclarOrdenado(b->proximo, a); // Chamada recursiva para o próximo nó
    }

    return resultado;
}

// Merge sort recursivo, que retorna novo inicio
No *mergeSortLista(No *inicio) {
    // Caso base: lista vazia ou com 1 elemento
    if (inicio == NULL || inicio->proximo == NULL) {
        return inicio;
    }

    No *esquerda;
    No *direita;
    dividirLista(inicio, &esquerda, &direita);

    esquerda = mergeSortLista(esquerda);
    direita = mergeSortLista(direita);

    return mesclarOrdenado(esquerda, direita);
}

// Wrapper que atualiza o inicio e o fim da lista após o sort
void ordenarLista(Lista *lista) {
    if (lista->tamanho <= 1) return; // Se possui um único elemento não precisa ordenar

    // Obtém novo inicio com mergeSort
    lista->inicio = mergeSortLista(lista->inicio);

    // Recalcula o fim (necessário após o sort)
    No *atual = lista->inicio;
    while (atual->proximo != NULL) {
        atual = atual->proximo;
    }
    lista->fim = atual;
}

// ##########################################################################################################################
//          --- DADOS ---
// ##########################################################################################################################
void lerEXIFFoto(const char *caminho, DadosExif *dados) {
    ExifData *exif = exif_data_new_from_file(caminho);
    if (exif == NULL) {
        printf("%s'%s' -> Nenhum dado exif encontrado.\n%s", VERMELHO, caminho, RESET);
        return;
    }

    dados->valido = 0; // Começa inválido
    int nao_ok = 0; // Nada está ok

    // Obtém a data
    ExifEntry *data_entrada = exif_content_get_entry(exif->ifd[EXIF_IFD_0], EXIF_TAG_DATE_TIME);

    // Se encontrou grava no struct
    if (data_entrada && data_entrada->data) {
        snprintf(dados->data, sizeof(dados->data), "%.*s", data_entrada->size, data_entrada->data);
    } else {
        printf("%s'%s' -> Data não encontrada!\n%s", VERMELHO, caminho, RESET);

        nao_ok++;
    }
    
    // Latitude
    ExifEntry *latitude_entrada = exif_content_get_entry(exif->ifd[EXIF_IFD_GPS], EXIF_TAG_GPS_LATITUDE);
    ExifEntry *latitude_ref = exif_content_get_entry(exif->ifd[EXIF_IFD_GPS], EXIF_TAG_GPS_LATITUDE_REF);

    if (latitude_entrada && latitude_entrada->data &&
        latitude_ref && latitude_ref->data
    ) {
        // Pega o byte order
        ExifByteOrder byte_order = exif_data_get_byte_order(exif);
        // Extrai o rational
        ExifRational r0 = exif_get_rational(latitude_entrada->data, byte_order);
        ExifRational r1 = exif_get_rational(latitude_entrada->data + sizeof(ExifRational), byte_order);
        ExifRational r2 = exif_get_rational(latitude_entrada->data + 2 * sizeof(ExifRational), byte_order);

        // Grava todos os dados no struct
        dados->latitude.graus = (double) r0.numerator / r0.denominator;
        dados->latitude.minutos = (double) r1.numerator / r2.denominator;
        dados->latitude.segundos = (double) r2.numerator / r2.denominator;
        dados->latitude.referencial = (char) latitude_ref->data[0];
    } else {
        // Se faltou algo, está incompleto as coordenadas        
        printf("%s'%s' -> Coordenadas de latitude incompletas!\n%s", VERMELHO, caminho, RESET);

        nao_ok++;
    }

    ExifEntry *longitude_entrada = exif_content_get_entry(exif->ifd[EXIF_IFD_GPS], EXIF_TAG_GPS_LONGITUDE);
    ExifEntry *longitude_ref = exif_content_get_entry(exif->ifd[EXIF_IFD_GPS], EXIF_TAG_GPS_LONGITUDE_REF);

    // Longitude
    if (longitude_entrada && longitude_entrada->data &&
        longitude_ref && longitude_ref->data
    ) {
        // Pega o byte order
        ExifByteOrder byte_order = exif_data_get_byte_order(exif);
        // Extrai o rational
        ExifRational r0 = exif_get_rational(longitude_entrada->data, byte_order);
        ExifRational r1 = exif_get_rational(longitude_entrada->data + sizeof(ExifRational), byte_order);
        ExifRational r2 = exif_get_rational(longitude_entrada->data + 2 * sizeof(ExifRational), byte_order);

        // Grava todos os dados no struct
        dados->longitude.graus = (double) r0.numerator / r0.denominator;
        dados->longitude.minutos = (double) r1.numerator / r2.denominator;
        dados->longitude.segundos = (double) r2.numerator / r2.denominator;
        dados->longitude.referencial = (char) longitude_ref->data[0];
    } else {
        // Se faltou algo, está incompleto as coordenadas
        printf("%s'%s' -> Coordenadas de longitude incompletas!\n%s", VERMELHO, caminho, RESET);

        nao_ok++;
    }

    // Se nenhum dado for incompleto, está válido
    if (nao_ok == 0) dados->valido = 1;

    // Se está válido imprime sucesso
    if (dados->valido) {
        printf("%s'%s' -> Sucesso!\n%s", VERDE, caminho, RESET);
    }

    exif_data_unref(exif);
}

// Função utilitário que converte o formato DMS para decimal
double converterDecimal(Coordenadas *c) {
    double decimal = c->graus + (c->minutos / 60.0) + (c->segundos / 3600.0);

    // Se for South ou West, as coordenadas ficam negativas, converte para negativo
    if (c->referencial == 'S' || c->referencial == 'W') {
        decimal = -decimal;
    }

    return decimal;
}

int compararCoordenadas(const void *a, const void *b) {
    Arquivo *arqA = (Arquivo*) a;
    Arquivo *arqB = (Arquivo*) b;

    // Converte coordenadas para decimal
    double a_lat = converterDecimal(&arqA->dados.latitude);
    double a_long = converterDecimal(&arqA->dados.longitude);
    double b_lat = converterDecimal(&arqB->dados.latitude);
    double b_long = converterDecimal(&arqB->dados.longitude);

    // Calcula a distância de A
    double distanciaA = sqrt(
        pow(a_lat, 2) + pow(a_long, 2)
    );

    // Calcula a distância de B
    double distanciaB = sqrt(
        pow(b_lat, 2) + pow(b_long, 2)
    );

    return (distanciaA > distanciaB) - (distanciaA < distanciaB);
}

// Retorna verdadeiro ou falso se uma coordenada está dentro do quadrante de coordenadas
// Aceita coordenadas em decimal
int estaDentroDoQuadrante(
    double lat, double lon, 
    double lat_min, double lon_min, 
    double lat_max, double lon_max
) {
    return (lat >= lat_min &&
            lat <= lat_max &&
            lon >= lon_min &&
            lon <= lon_max
    );
}

// Função utilitária que verifica se um arquivo tem a extensão no final
// Case insensitive
int temExtensao(const char *nome, const char *ext) {
    size_t nome_len = strlen(nome);
    size_t ext_len = strlen(ext);

    if (nome_len < ext_len) {
        return 0; // Inválido
    }

    const char *sufixo = nome + nome_len - ext_len;
    for (size_t i = 0; i < ext_len; i++) {
        char a = sufixo[i];
        char b = ext[i];

        if (a >= 'A' && a <= 'Z') a += 32;
        if (b >= 'A' && b <= 'Z') b += 32;

        if (a != b) return 0;
    }

    return 1;
}

// Coleta fotos no quadrante e retorna uma lista com as fotos
Lista *coletaFotosNoQuadrante(
    const char *diretorio,
    double lat_min, double lon_min,
    double lat_max, double lon_max
) {
    // Alocação dinâmica
    Lista *lista = malloc(sizeof(Lista));
    if (lista == NULL) {
        perror("Erro ao alocar a lista dinâmicamente");
        return NULL;
    }

    inicializarLista(lista);

    DIR *dir = opendir(diretorio);
    if (dir == NULL) {
        perror("Erro ao abrir diretório");
        free(lista);
        return NULL;
    }

    struct dirent *entrada;
    char caminho[DIR_SIZE];

    while ((entrada = readdir(dir)) != NULL) {
        if (!temExtensao(entrada->d_name, EXTENSAO_FOTO) &&
            !temExtensao(entrada->d_name, EXTENSAO_FOTO_ALT)) {
            continue;
        }

        snprintf(caminho, sizeof(caminho), "%s/%s", diretorio, entrada->d_name);

        Arquivo arq;
        memset(&arq, 0, sizeof(arq));
        lerEXIFFoto(caminho, &arq.dados);

        if (!arq.dados.valido) continue;

        double lat = converterDecimal(&arq.dados.latitude);
        double lon = converterDecimal(&arq.dados.longitude);

        if (!estaDentroDoQuadrante(lat, lon, lat_min, lon_min, lat_max, lon_max)) continue;

        snprintf(arq.nome, sizeof(arq.nome), "%s", entrada->d_name);
        inserirNoFinal(lista, &arq);
    }

    // Ordena por data (mais antiga para a mais nova)
    ordenarLista(lista);

    closedir(dir);
    return lista;
}

// ##########################################################################################################################
//          --- UTILITÁRIOS ---
// ##########################################################################################################################
// Imprime a lista de fotos
void imprimirLista(Lista *lista) {
    if (lista->tamanho == 0) {
        printf("\nNenhuma foto encontrada.\n");
        return;
    }

    printf("\n");
    printf("%-6s %-60s %-20s %-12s %-12s\n", "Pos", "Nome", "Data", "Latitude", "Longitude");
    printf("%.6s %.60s %.20s %.12s %.12s\n", "------", "------------------------------------------------------------", "--------------------", "------------", "------------");

    No *atual = lista->inicio;
    int pos = 1;

    while (atual != NULL) {
        double lat = converterDecimal(&atual->dados.dados.latitude);
        double lon = converterDecimal(&atual->dados.dados.longitude);

        // Imprime no terminal
        printf("%-6d %-60s %-20s %-12.6f %-12.6f\n", pos, atual->dados.nome, atual->dados.dados.data, lat, lon);

        atual = atual->proximo;
        pos++;
    }

    printf("\n%d foto(s) encontrada(s).\n", lista->tamanho);
}

// Função utilitária que salva os dados da lista num arquivo .csv para persistência
int salvarCSV(Lista *lista, const char *arquivo_saida) {
    FILE *arq = fopen(arquivo_saida, "w");
    if (arq == NULL) {
        perror("Erro ao criar arquivo .csv");
        return 0;
    }
        
    // Cabeçalho do arquivo
    fprintf(arq, "posicao;nome;data;latitude;longitude\n");

    No *atual = lista->inicio;
    int pos = 1;

    // Percorre os nós da lista até o fim
    while (atual != NULL) {
        double lat = converterDecimal(&atual->dados.dados.latitude);
        double lon = converterDecimal(&atual->dados.dados.longitude);

        // Salva no arquivo
        fprintf(arq, "%d;%s;%s;%.6f;%.6f\n", pos, atual->dados.nome, atual->dados.dados.data, lat, lon);

        atual = atual->proximo;
        pos++;
    }

    printf("Resultado salvo em '%s'\n", arquivo_saida);

    fclose(arq);
    return 1;
}

// Função utilitária que lê um arquivo .csv salvo e imprime para o usuário
// Para isso ele lê e reconstroi os dados na estrutura de lista
int imprimirCSV(const char *arquivo_csv) {
    FILE *arq = fopen(arquivo_csv, "r");
    if (arq == NULL) {
        perror("Erro ao ler arquivo .csv");
        return 0;
    }
        
    char buffer[BUFFER_SIZE];
    Arquivo temp;
    double lat;
    double lon;
    int pos = 1;

    printf("%-6s %-60s %-20s %-12s %-12s\n", "Pos", "Nome", "Data", "Latitude", "Longitude");
    printf("%.6s %.60s %.20s %.12s %.12s\n", "------", "------------------------------------------------------------", "--------------------", "------------", "------------");

    while (fgets(buffer, sizeof(buffer), arq) != NULL) {
        if (sscanf(buffer, "%d;%255[^;];%19[^;];%lf;%lf",
            &temp.id, temp.nome, temp.dados.data, &lat, &lon) == 5) {
            printf("%-6d %-60s %-20s %-12.6f %-12.6f\n", pos, temp.nome, temp.dados.data, lat, lon);
            pos++;
        }
    }

    printf("\n%d foto(s) encontrada(s).\n", pos-1);

    fclose(arq);
    return 1;
}

// Função utiliária que faz o parsing das coordenadas no struct
int parseCoordenadas(const char *str, Coordenadas *c) {
    int scan = sscanf(str, "%lf,%lf,%lf,%c",
        &c->graus,
        &c->minutos,
        &c->segundos,
        &c->referencial
    );

    return scan == 4; // Se leu tudo, retorna 1, se não retorna 0
}

// Imprime ajuda para o usuário
void exibirAjuda(char *prog) {
    printf("Uso: %s --create --dir <dir> --lat-min <coord> --lon-min <coord> \\\n", prog);
    printf("                            --lat-max <coord> --lon-max <coord> [--output <arquivo>]\n\n");

    printf("Cria uma timeline ordenada de fotos dentro de um quadrante geográfico.\n");
    printf("Lê metadados EXIF de arquivos JPEG ou JPG e filtra por coordenadas GMS.\n\n");

    printf("Formato de coordenada: graus,minutos,segundos,referencial\n");
    printf("    Exemplo latitude:              23,30,15,S\n");
    printf("    Exemplo longitude:             46,38,0,W\n\n");

    printf("Modos:\n");
    printf("    -c, --create, --criar          Cria a lista de fotos no quadrante\n");
    printf("    -h, --help,   --ajuda          Exibe esta ajuda\n");
    printf("    -i, --info                     Exibe informações do programa\n");

    printf("Opções:\n");
    printf("    -d, --dir     <diretorio>      Diretório com as fotos JPEG   (obrigatório)\n");
    printf("    -l, --lat-min <coordenada>     Latitude mínima do quadrante  (obrigatório)\n");
    printf("    -g, --lon-min <coordenada>     Longitude mínima do quadrante (obrigatório)\n");
    printf("    -L, --lat-max <coordenada>     Latitude máxima do quadrante  (obrigatório)\n");
    printf("    -G, --lon-max <coordenada>     Longitude máxima do quadrante (obrigatório)\n");
    printf("    -o, --output  <arquivo>        Salva lista em arquivo CSV    (opcional)\n");
    printf("    -p, --print,  <arquivo>        Imprime dados de arquivo CSV  (obrigatório)\n\n");

    printf("Exemplo:\n");
    printf("  %s --create --dir ./fotos \\\n", prog);
    printf("      --lat-min 23,30,0,S --lon-min 46,0,0,W \\\n");
    printf("      --lat-max 24,0,0,S  --lon-max 47,0,0,W \\\n");
    printf("      --output resultado.csv\n");
}

// Imprime inforamções do programa
void info(char *prog) {
    printf("geoshot - timeline de fotos por coordenadas geográficas\n");
    printf("V 1.0\n");
    printf("Ferramenta CLI para filtrar e ordenar fotos JPEG por localização geográfica e data.\n\n");

    printf("Descrição:\n");
    printf("    Lê um diretório de arquivos JPEG, extrai metadados EXIF de cada foto\n");
    printf("    (data de criação e coordenadas GPS), filtra as fotos dentro de um\n");
    printf("    quadrante geográfico definido por coordenadas mínimas e máximas de\n");
    printf("    latitude e longitude, ordena o resultado por data (mais antiga primeiro)\n");
    printf("    e imprime a lista no terminal. Permite salvar a lista em arquivo CSV.\n");
    printf("    Também permite imprimir arquivo CSV guardado.\n\n");

    printf("Detalhes técnicos:\n");
    printf("    Suporte a arquivos .jpg e .jpeg\n");
    printf("    Coordenadas de entrada no formato GMS (graus, minutos, segundos, referencial)\n");
    printf("    Coordenadas de saída impressas e armazenadas no formato decimal\n");
    printf("    Ordenação via merge sort em lista encadeada dinâmica\n");
    printf("    Saída em CSV com posição, nome, data e coordenadas decimais\n\n");

    printf("Uso:\n");
    printf("  %s --help     Exibe ajuda completa com exemplos\n", prog);
    printf("  %s --create   Cria a timeline (ver --help para opções)\n\n", prog);

    printf("Autor: Canhete\n");
}

// Apenas um struct para guardar as opções verbosas de comando
static struct option opcoes_verbosas[] = {
    // nome, requer_argumento?, 0, sufixo
    {"criar", no_argument, 0, 'c'},
    {"create", no_argument, 0, 'c'},
    {"imprimir", required_argument, 0, 'p'},
    {"print", required_argument, 0, 'p'},
    {"latitude-minima", required_argument, 0, 'l'},
    {"lat-min", required_argument, 0, 'l'},
    {"longitude-minima", required_argument, 0, 'g'},
    {"lon-min", required_argument, 0, 'l'},
    {"latitude-maxima", required_argument, 0, 'L'},
    {"lat-max", required_argument, 0, 'L'},
    {"longitude-maxima", required_argument, 0, 'G'},
    {"lon-max", required_argument, 0, 'G'},
    {"dir", required_argument, 0, 'd'},
    {"entrada", required_argument, 0, 'd'},
    {"output", required_argument, 0, 'o'},
    {"saida", required_argument, 0, 'o'},
    {"ajuda", no_argument, 0, 'h'},
    {"help", no_argument, 0, 'h'},
    {"info", no_argument, 0, 'i'},
    {0, 0, 0, 0}
};

// ##########################################################################################################################
//          --- PROGRAMA PRINCIPAL ---
// ##########################################################################################################################
int main(int argc, char *argv[]) {
    // Todos os argumentos convertidos que serão usados no programa
    int modo_criar = 0;
    int modo_imprimir = 0;
    char *str_lat_min = NULL;
    char *str_lon_min = NULL;
    char *str_lat_max = NULL;
    char *str_lon_max = NULL;
    char *diretorio = NULL;
    char *arquivo_saida = NULL;
    char *arquivo_impressao = NULL;

    int opt;

    // Loop para obter os argumentos necessários
    while ((opt = getopt_long(argc, argv, "cp:l:g:L:G:d:o:hi", opcoes_verbosas, NULL)) != -1) {
        switch(opt) {
            case 'c':
                modo_criar = 1;
                break;

            case 'p':
                modo_imprimir = 1;
                arquivo_impressao = optarg;
                break;

            case 'l':
                str_lat_min = optarg;
                break;

            case 'g':
                str_lon_min = optarg;
                break;

            case 'L':
                str_lat_max = optarg;
                break;

            case 'G':
                str_lon_max = optarg;
                break;

            case 'd':
                diretorio = optarg;
                break;

            case 'o':
                arquivo_saida = optarg;
                break;

            case 'h':
                exibirAjuda(argv[0]);
                return 0;

            case 'i':
                info(argv[0]);    
                return 1;

            case '?':
                fprintf(stderr, "Use %s -h para ajuda.\n", argv[0]);
                return 1;

            default:
                break;
        }
    }

    // Modo de criação de timeline
    if (modo_criar) {
        // Valida argumentos obritórios para criar timeline
        int erro = 0;

        // Valida cada argumento de coordenada fornecido
        if (diretorio == NULL) { 
            fprintf(stderr, "Faltando: --dir\n");
            erro = 1;
        }

        if (str_lat_min == NULL) { 
            fprintf(stderr, "Faltando: --lat-min\n");
            erro = 1;
        }

        if (str_lon_min == NULL) { 
            fprintf(stderr, "Faltando: --lon-min\n");
            erro = 1;
        }

        if (str_lat_max == NULL) {
            fprintf(stderr, "Faltando: --lat-max\n");
            erro = 1;
        }

        if (str_lon_max == NULL) { 
            fprintf(stderr, "Faltando: --lon-max\n");
            erro = 1;
        }

        if (erro) {
            fprintf(stderr, 
                "Exemplo: %s --create --dir ./fotos --lat-min 23,20,15,S --lon-min 46,38,0,W --lat-max 64,30,15,N --lon-max 56,21,10,E --output resultado.csv\n", argv[0]
            );
            return 1;
        }

        Coordenadas lat_min;
        Coordenadas lon_min;
        Coordenadas lon_max;
        Coordenadas lat_max;

        // Valida as coordenadas
        if (!parseCoordenadas(str_lat_min, &lat_min)) {
            fprintf(stderr, "Formato inválido em --lat-min: '%s'\n", str_lat_min);
            return 1;
        }
        if (!parseCoordenadas(str_lat_max, &lat_max)) {
            fprintf(stderr, "Formato inválido em --lat-max: '%s'\n", str_lat_max);
            return 1;
        }
        if (!parseCoordenadas(str_lon_min, &lon_min)) {
            fprintf(stderr, "Formato inválido em --lon-min: '%s'\n", str_lon_min);
            return 1;
        }
        if (!parseCoordenadas(str_lon_max, &lon_max)) {
            fprintf(stderr, "Formato inválido em --lon-max: '%s'\n", str_lon_max);
            return 1;
        }

        // Valida arquivo de output
        if (arquivo_saida != NULL) {
            if (!temExtensao(arquivo_saida, ".csv")) {
                fprintf(stderr, "Arquivo '%s' não tem extensão .csv\n", arquivo_saida);
                return 1;
            }
        }

        // Converte para decimal as coordenadas
        double lat_min_dec = converterDecimal(&lat_min);
        double lat_max_dec = converterDecimal(&lat_max);
        double lon_min_dec = converterDecimal(&lon_min);
        double lon_max_dec = converterDecimal(&lon_max);


        printf("Modo: criar lista\n");
        printf("Diretório: %s\n", diretorio);
        printf("Quadrante : min{%.6f, %.6f}, max{%.6f, %.6f}\n", 
                lat_min_dec, lon_min_dec, lat_max_dec, lon_max_dec);
        if (arquivo_saida != NULL) printf("Saída: %s\n\n", arquivo_saida);

        // Coleta as fotos de acordo com os parâmetros obtidos e tratados
        Lista *lista = coletaFotosNoQuadrante(
            diretorio,
            lat_min_dec, lon_min_dec,
            lat_max_dec, lon_max_dec
        );

        if (lista == NULL) return 1; // Erro ao alocar lista

        imprimirLista(lista);
        if (arquivo_saida != NULL) { // Novamente verifica se arquivo de saída realmente não é nulo
            salvarCSV(lista, arquivo_saida);
        }
        liberarLista(lista);
        free(lista);

        return 0;
    }

    if (modo_imprimir) {
        int erro = 0;
        
        // Valida argumento obrigatório
        if (arquivo_impressao == NULL) { 
            fprintf(stderr, "Faltando: --print\n");
            erro = 1;
        }

        if (erro) {
            fprintf(stderr, 
                "Exemplo: %s --print ./resultado.csv ./\n", argv[0]
            );
            return 1;
        }

        // Valida se tem extensão .csv
        if (!temExtensao(arquivo_impressao, ".csv")) {
            fprintf(stderr, "Arquivo '%s' não tem extensão .csv\n", arquivo_saida);
            return 1;
        }

        // Modo de impressão
        printf("Modo: imprimir arquivo CSV\n");
        printf("Arquivo: %s\n\n", arquivo_impressao);
        
        imprimirCSV(arquivo_impressao);
        return 0;
    }

    fprintf(stderr, 
        "Nenhuma ação especificada. Use %s -h para ajuda\n", argv[0]
    );

    return 1;
}