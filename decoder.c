// Aluno: Gustavo Menezes Lima Marques
// Matricula: 20261045050140
// Avaliacao 04: Trabalho final
// 04.505.23 - 2026.2 - Prof. Daniel Ferreira
// Compilador: gcc 15.2.0 - 16ubuntu1
#include <stdio.h>
#include <stdlib.h>
#include "lib/bitstream.h"
#include "lib/pgm.h"

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <entrada.bin> <reconstruida.pgm>\n", argv[0]);
        return 1;
    }

    Bitstream *bs = abrir_bitstream(argv[1], 'r');
    if (!bs) {
        perror("Erro ao abrir o arquivo de bitstream");
        return 1;
    }

    int lado = 128 << ler_bits(bs, 2);
    int tamanho_bloco = 1 << ler_bits(bs, 3);
    ler_bits(bs, 3);

    struct pgm imagem_reconstruida;
    imagem_reconstruida.tipo = 5;
    imagem_reconstruida.c = lado;
    imagem_reconstruida.r = lado;
    imagem_reconstruida.mv = 255;
    imagem_reconstruida.pData = (unsigned char *)malloc((size_t)lado * (size_t)lado * sizeof(unsigned char));

    if (!imagem_reconstruida.pData) {
        perror("Erro ao alocar memoria para a imagem reconstruida");
        fechar_bitstream(bs);
        return 1;
    }

    for (int y = 0; y < lado; y += tamanho_bloco) {
        for (int x = 0; x < lado; x += tamanho_bloco) {
            unsigned char tom_alto = (unsigned char)ler_bits(bs, 8);
            unsigned char tom_baixo = (unsigned char)ler_bits(bs, 8);

            for (int by = 0; by < tamanho_bloco; by++) {
                for (int bx = 0; bx < tamanho_bloco; bx++) {
                    int bit = ler_bit(bs);
                    int indice = (y + by) * lado + (x + bx);
                    imagem_reconstruida.pData[indice] = (bit == 1) ? tom_alto : tom_baixo;
                }
            }
        }
    }

    fechar_bitstream(bs);

    writePGMImage(&imagem_reconstruida, argv[2]);
    free(imagem_reconstruida.pData);

    return 0;
}