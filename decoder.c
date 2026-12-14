// Aluno: Gustavo Menezes Lima Marques
// Matricula: 20261045050140
// Avaliacao 04: Trabalho final
// 04.505.23 - 2026.2 - Prof. Daniel Ferreira
// Compilador: gcc 15.2.0 - 16ubuntu1
#include <stdio.h>
#include <stdlib.h>
#include "btc.h"
#include "pgm.h"

int main(int argc, char *argv[]) {
    FILE *entrada;
    long tamanho_arquivo;
    unsigned char *dados;
    unsigned char *pixels = NULL;
    int lado = 0;
    char erro[128] = "";
    struct pgm imagem_reconstruida;

    if (argc != 3) {
        fprintf(stderr, "Uso: %s <entrada.bin> <reconstruida.pgm>\n", argv[0]);
        return 1;
    }

    entrada = fopen(argv[1], "rb");
    if (!entrada) {
        perror("Erro ao abrir o arquivo de bitstream");
        return 1;
    }

    if (fseek(entrada, 0, SEEK_END) != 0) {
        fclose(entrada);
        fprintf(stderr, "Erro ao ler o tamanho do bitstream.\n");
        return 1;
    }
    tamanho_arquivo = ftell(entrada);
    if (tamanho_arquivo < 0) {
        fclose(entrada);
        fprintf(stderr, "Erro ao ler o tamanho do bitstream.\n");
        return 1;
    }
    rewind(entrada);

    dados = (unsigned char *)malloc((size_t)(tamanho_arquivo > 0 ? tamanho_arquivo : 1));
    if (!dados) {
        fclose(entrada);
        fprintf(stderr, "Erro ao alocar memoria para o bitstream.\n");
        return 1;
    }

    if (tamanho_arquivo > 0 && fread(dados, 1, (size_t)tamanho_arquivo, entrada) != (size_t)tamanho_arquivo) {
        fclose(entrada);
        free(dados);
        fprintf(stderr, "Erro ao ler o arquivo de bitstream.\n");
        return 1;
    }
    fclose(entrada);

    if (btc_decodificar(dados, (size_t)tamanho_arquivo, &pixels, &lado, erro, (int)sizeof(erro)) < 0) {
        fprintf(stderr, "Erro na decodificacao: %s\n", erro);
        free(dados);
        return 1;
    }
    free(dados);

    imagem_reconstruida.tipo = 5;
    imagem_reconstruida.c = lado;
    imagem_reconstruida.r = lado;
    imagem_reconstruida.mv = 255;
    imagem_reconstruida.pData = pixels;

    writePGMImage(&imagem_reconstruida, argv[2]);
    free(pixels);

    return 0;
}