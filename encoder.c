/*********************************************************/
/* Aluno: Francisco Gabriel dos Santos Vieira            */
/* Matricula: 20261045050639                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao MinGW-W64 x86_64-ucrt-posix-seh*/
/*********************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pgm.h"
#include "btc.h"

int main(int argc, char **argv){
    struct pgm img;
    ParametrosBTC parametros;
    EstatisticasBTC est;
    unsigned char *pixels = NULL;
    unsigned char *bitstream = NULL;
    char erro[128] = "";
    int largura, altura, maxval;
    long bytes;
    FILE *saida;

    btc_parametros_padrao(&parametros);

    if(argc == 5 && strcmp(argv[3], "--bpp") == 0){
        parametros.bpp_alvo = atof(argv[4]);
    }else if(argc != 3){
        fprintf(stderr, "Uso: %s entrada.pgm saida.bin [--bpp X]  (padrao: 1.0)\n", argv[0]);
        return 1;
    }

    readPGMImage(&img, argv[1]);
    if(img.tipo != 2 && img.tipo != 5){
        fprintf(stderr, "Erro: formato PGM nao suportado.\n");
        free(img.pData);
        return 1;
    }
    largura = img.c;
    altura = img.r;
    maxval = img.mv;
    pixels = img.pData;
    if(largura != altura || !btc_lado_valido(largura)){
        fprintf(stderr, "Erro: a imagem deve ser quadrada com lado 128, 256, 512 ou 1024 (recebida %dx%d).\n",
                largura, altura);
        free(pixels);
        return 1;
    }
    if(maxval > 255){
        fprintf(stderr, "Erro: maxval maior que 255 nao e suportado.\n");
        free(pixels);
        return 1;
    }

    bytes = btc_codificar(pixels, largura, &parametros, &bitstream, &est, erro, (int)sizeof(erro));
    free(pixels);
    if(bytes < 0){
        fprintf(stderr, "Erro na codificacao: %s\n", erro);
        return 1;
    }

    saida = fopen(argv[2], "wb");
    if(saida == NULL || fwrite(bitstream, 1, (size_t)bytes, saida) != (size_t)bytes){
        fprintf(stderr, "Erro: nao foi possivel gravar %s\n", argv[2]);
        if(saida != NULL){
            fclose(saida);
        }
        free(bitstream);
        return 1;
    }
    fclose(saida);
    free(bitstream);

    printf("Arquivo: %s (%ld bytes) | bpp = %.4f\n", argv[2], bytes,
           8.0 * (double)bytes / ((double)largura * largura));
    printf("bits dos tons = %d | PSNR estimado = %.2f dB (use o avaliador para o valor oficial)\n",
           est.bits_tom, est.psnr);
    printf("folhas: uniformes = %ld, completo = %ld, metade = %ld, quarto = %ld | lambda = %.4f\n",
           est.folhas[0], est.folhas[1], est.folhas[2], est.folhas[3], est.lambda);
    return 0;
}
