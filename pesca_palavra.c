#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <pthread.h>

typedef struct {
    int linhas;
    int colunas;
    char **matriz;
} Grid;

typedef struct {
    int encontrada;
    int linha;
    int coluna;
    char direcao[20];
} Resultado;

typedef struct {
    int id;
    char *palavra;
    unsigned char **marcacao;
} ThreadArgs;

Grid grid;
Resultado *resultados;

const char *direcao_to_string(int di, int dj) {
    if (di == 0 && dj == 1) return "direita";
    if (di == 0 && dj == -1) return "esquerda";
    if (di == 1 && dj == 0) return "baixo";
    if (di == -1 && dj == 0) return "cima";
    if (di == 1 && dj == 1) return "baixo/direita";
    if (di == 1 && dj == -1) return "baixo/esquerda";
    if (di == -1 && dj == 1) return "cima/direita";
    if (di == -1 && dj == -1) return "cima/esquerda";
    return "unknown";
}

void *buscar_palavra(void *arg) {
    ThreadArgs *args = (ThreadArgs *)arg;
    char *palavra = args->palavra;
    int len = strlen(palavra);
    int direcoes[8][2] = {{0,1}, {1,0}, {1,1}, {1,-1}, {0,-1}, {-1,0}, {-1,-1}, {-1,1}};

    for (int i = 0; i < grid.linhas; i++) {
        for (int j = 0; j < grid.colunas; j++) {
            for (int d = 0; d < 8; d++) {
                int di = direcoes[d][0];
                int dj = direcoes[d][1];
                int fim_i = i + (len-1)*di;
                int fim_j = j + (len-1)*dj;
                if (fim_i < 0 || fim_i >= grid.linhas || fim_j < 0 || fim_j >= grid.colunas) continue;
                int k;
                for (k = 0; k < len; k++) {
                    int ni = i + k*di;
                    int nj = j + k*dj;
                    if (grid.matriz[ni][nj] != palavra[k]) break;
                }
                if (k == len) {
                    resultados[args->id].encontrada = 1;
                    resultados[args->id].linha = i;
                    resultados[args->id].coluna = j;
                    strcpy(resultados[args->id].direcao, direcao_to_string(di, dj));
                    for (k = 0; k < len; k++) {
                        int ni = i + k*di;
                        int nj = j + k*dj;
                        args->marcacao[ni][nj] = 1;
                    }
                    goto encontrou;
                }
            }
        }
    }
    resultados[args->id].encontrada = 0;
encontrou:
    pthread_exit(NULL);
}

int main() {
    FILE *fp = fopen("cacapalavras.txt", "r");
    if (!fp) {
        perror("Erro ao abrir arquivo de entrada");
        return 1;
    }

    int linhas, colunas;
    fscanf(fp, "%d %d", &linhas, &colunas);
    while (fgetc(fp) != '\n');

    grid.linhas = linhas;
    grid.colunas = colunas;
    grid.matriz = malloc(linhas * sizeof(char *));
    for (int i = 0; i < linhas; i++) {
        grid.matriz[i] = malloc(colunas + 1);
        fgets(grid.matriz[i], colunas + 1, fp);
        while (fgetc(fp) != '\n');
    }

    char **palavras = NULL;
    int num_palavras = 0;
    char palavra[100];
    while (fscanf(fp, "%s", palavra) != EOF) {
        palavras = realloc(palavras, (num_palavras + 1) * sizeof(char *));
        palavras[num_palavras] = strdup(palavra);
        num_palavras++;
    }
    fclose(fp);

    resultados = malloc(num_palavras * sizeof(Resultado));
    for (int i = 0; i < num_palavras; i++) {
        resultados[i].encontrada = 0;
    }

    unsigned char ***matrizes_threads = malloc(num_palavras * sizeof(unsigned char **));
    ThreadArgs *args = malloc(num_palavras * sizeof(ThreadArgs));
    for (int i = 0; i < num_palavras; i++) {
        matrizes_threads[i] = malloc(linhas * sizeof(unsigned char *));
        for (int l = 0; l < linhas; l++) {
            matrizes_threads[i][l] = calloc(colunas, sizeof(unsigned char));
        }
        args[i].id = i;
        args[i].palavra = palavras[i];
        args[i].marcacao = matrizes_threads[i];
    }

    unsigned char **marcacao_final = calloc(linhas, sizeof(unsigned char *));
    for (int l = 0; l < linhas; l++) {
        marcacao_final[l] = calloc(colunas, sizeof(unsigned char));
    }

    pthread_t *threads = malloc(num_palavras * sizeof(pthread_t));
    for (int i = 0; i < num_palavras; i++) {
        pthread_create(&threads[i], NULL, buscar_palavra, &args[i]);
    }

    for (int i = 0; i < num_palavras; i++) {
        pthread_join(threads[i], NULL);
    }

    for (int t = 0; t < num_palavras; t++) {
        for (int i = 0; i < linhas; i++) {
            for (int j = 0; j < colunas; j++) {
                if (matrizes_threads[t][i][j]) {
                    marcacao_final[i][j] = 1;
                }
            }
        }
    }

    for (int i = 0; i < linhas; i++) {
        for (int j = 0; j < colunas; j++) {
            if (marcacao_final[i][j]) {
                grid.matriz[i][j] = toupper(grid.matriz[i][j]);
            }
        }
    }

    FILE *fout = fopen("saida.txt", "w");
    for (int i = 0; i < linhas; i++) {
        fprintf(fout, "%s\n", grid.matriz[i]);
    }
    for (int i = 0; i < num_palavras; i++) {
        if (resultados[i].encontrada) {
            // Adiciona 1 para exibir posições a partir de 1
            fprintf(fout, "%s - (%d,%d):%s\n", palavras[i], resultados[i].linha + 1, resultados[i].coluna + 1, resultados[i].direcao);
        } else {
            fprintf(fout, "%s: não encontrada\n", palavras[i]);
        }
    }
    fclose(fout);

    for (int i = 0; i < linhas; i++) free(grid.matriz[i]);
    free(grid.matriz);
    for (int i = 0; i < num_palavras; i++) free(palavras[i]);
    free(palavras);
    free(resultados);
    for (int t = 0; t < num_palavras; t++) {
        for (int l = 0; l < linhas; l++) free(matrizes_threads[t][l]);
        free(matrizes_threads[t]);
    }
    free(matrizes_threads);
    for (int l = 0; l < linhas; l++) free(marcacao_final[l]);
    free(marcacao_final);
    free(args);
    free(threads);

    return 0;
}