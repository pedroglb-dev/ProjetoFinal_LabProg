/*********************************************************/
/* Aluno: Pedro Gilson Lima Brilhante
*/
/* Matricula: 20261045050280
*/
/* Avaliacao 04: Trabalho Final
*/
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira
*/
/* Compilador:gcc (GCC) 16.2.1 20261029 (Red Hat 16.2.1-3)
*/
/*********************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "pgm.h"
 
#define ARQUIVO_CSV "resultados.csv"
#define CABECALHO_CSV "imagem,largura,altura,bytes,bpp,mse,psnr,parametros\n"
#define PSNR_LIMITE_CSV 99.0
#define PARAMETROS_PADRAO "n/a"
#define TAMANHO_MAX_PARAMETROS 256
 
double calcular_mse(const unsigned char *original, const unsigned char *reconstruida, int largura, int altura)
{
    long long total = (long long)largura * altura;
    long long soma = 0;
 
    for (long long i = 0; i < total; i++) {
        int erro = original[i] - reconstruida[i];
        soma += erro * erro;
    }
    return (double)soma / (double)total;
}
 
double calcular_psnr(double mse)
{
    if (mse == 0.0) {
        return INFINITY;
    }
    return 10.0 * log10((255.0 * 255.0) / mse);
}
 
long tamanho_arquivo(const char *caminho)
{
    FILE *arquivo = fopen(caminho, "rb");
    long bytes;
 
    if (arquivo == NULL) {
        return -1;
    }
    fseek(arquivo, 0, SEEK_END);
    bytes = ftell(arquivo);
    fclose(arquivo);
    return bytes;
}
 
double calcular_bpp(long bytes, int largura, int altura)
{
    return (8.0 * bytes) / ((double)largura * altura);
}
 
const char *nome_base(const char *caminho)
{
    const char *barra = strrchr(caminho, '/');
    return (barra == NULL) ? caminho : barra + 1;
}
 
void sanitizar_parametros(const char *origem, char *destino, int tamanho)
{
    int i;
 
    for (i = 0; origem[i] != '\0' && i < tamanho - 1; i++) {
        char c = origem[i];
        destino[i] = (c == ',' || c == '\n' || c == '\r') ? ';' : c;
    }
    destino[i] = '\0';
}
 
int gravar_linha_csv(const char *imagem, int largura, int altura, long bytes,
                     double bpp, double mse, double psnr, const char *parametros)
{
    char parametros_limpos[TAMANHO_MAX_PARAMETROS];
    double psnr_csv = isinf(psnr) ? PSNR_LIMITE_CSV : psnr;
    FILE *arquivo = fopen(ARQUIVO_CSV, "r");
    int arquivo_existia = (arquivo != NULL);
 
    if (arquivo_existia) {
        fclose(arquivo);
    }
 
    arquivo = fopen(ARQUIVO_CSV, "a");
    if (arquivo == NULL) {
        return 0;
    }
    if (!arquivo_existia) {
        fputs(CABECALHO_CSV, arquivo);
    }
 
    sanitizar_parametros(parametros, parametros_limpos, TAMANHO_MAX_PARAMETROS);
    fprintf(arquivo, "%s,%d,%d,%ld,%.4f,%.2f,%.2f,%s\n", imagem, largura, altura, bytes, bpp, mse, psnr_csv, parametros_limpos);
    fclose(arquivo);
    return 1;
}
 
int tipo_valido(const struct pgm *imagem)
{
    return imagem->tipo == 2 || imagem->tipo == 5;
}
 
int main(int argc, char *argv[])
{
    struct pgm original, reconstruida;
    long bytes;
    double mse, psnr, bpp;
    const char *parametros = PARAMETROS_PADRAO;
 
    if (argc < 4 || argc > 5) {
        fprintf(stderr, "Uso: %s entrada.pgm reconstruida.pgm saida.bin [parametros]\n", argv[0]);
        return 1;
    }
    if (argc == 5) {
        parametros = argv[4];
    }
 
    readPGMImage(&original, argv[1]);
    readPGMImage(&reconstruida, argv[2]);
 
    if (!tipo_valido(&original) || !tipo_valido(&reconstruida)) {
        fprintf(stderr, "Erro: formato PGM nao suportado.\n");
        return 1;
    }
    if (original.c != reconstruida.c || original.r != reconstruida.r) {
        fprintf(stderr, "Erro: as imagens tem dimensoes diferentes.\n");
        free(original.pData);
        free(reconstruida.pData);
        return 1;
    }
 
    bytes = tamanho_arquivo(argv[3]);
    if (bytes < 0) {
        fprintf(stderr, "Erro: nao foi possivel abrir o bitstream.\n");
        free(original.pData);
        free(reconstruida.pData);
        return 1;
    }
 
    mse = calcular_mse(original.pData, reconstruida.pData, original.c, original.r);
    psnr = calcular_psnr(mse);
    bpp = calcular_bpp(bytes, original.c, original.r);
 
    printf("MSE  = %.4f\n", mse);
    printf("PSNR = %.2f dB\n", psnr);
    printf("bpp  = %.4f\n", bpp);
 
    if (!gravar_linha_csv(nome_base(argv[1]), original.c, original.r, bytes,
                          bpp, mse, psnr, parametros)) {
        fprintf(stderr, "Erro: nao foi possivel gravar %s.\n", ARQUIVO_CSV);
    }
 
    free(original.pData);
    free(reconstruida.pData);
    return 0;
}