/*********************************************************/
/* Aluno: Francisco Gabriel dos Santos Vieira            */
/* Matricula: 20261045050639                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao MinGW-W64 x86_64-ucrt-posix-seh*/
/*********************************************************/
#ifndef BTC_H
#define BTC_H

#include <stddef.h>
#include "bitstream.h"

#define BTC_MAX_LADO_BLOCO 16
#define BTC_MAX_PIXELS (BTC_MAX_LADO_BLOCO * BTC_MAX_LADO_BLOCO)
#define BTC_TAM_CABECALHO 2

typedef enum { BTC_MODO_BASICO = 0, BTC_MODO_ADAPTATIVO = 1 } ModoBTC;
typedef enum { BTC_LIMIAR_MEDIA = 0, BTC_LIMIAR_OTIMO = 1 } LimiarBTC;

#define BTC_FOLHA_UNIFORME 0
#define BTC_FOLHA_MAPA_COMPLETO 1
#define BTC_FOLHA_MAPA_METADE 2
#define BTC_FOLHA_MAPA_QUARTO 3
#define BTC_NUM_MODOS 4

typedef struct {
    ModoBTC modo;
    int bloco_min;
    int bloco_max;
    int bits_tom;     
    LimiarBTC limiar;
    double bpp_alvo;   
    double lambda;     
} ParametrosBTC;

typedef struct {
    int bits_tom;
    double lambda;
    long bytes;
    double mse;
    double psnr;
    long folhas[BTC_NUM_MODOS];
} EstatisticasBTC;

typedef struct {
    int n;
    int k;
    int q;
    int uniforme;
    int aq;
    int bq;
    int a;
    int b;
    unsigned char p[BTC_MAX_PIXELS];
    long long dist;
} BlocoBTC;

void btc_escrever_erro(char *erro, int tamanho, const char *mensagem);
void btc_escrever_cabecalho(EscritorBits *eb, int lado, int lgMax, int lgMin, int bitsTom, int adaptativo);
void btc_preencher_estatisticas(EstatisticasBTC *est, int bits, double lambda, long bytes,
                                long long sse, int lado, const long *folhas);

long arvore_codificar(const unsigned char *imagem, int lado, const ParametrosBTC *p,
                      unsigned char **saida, EstatisticasBTC *est, char *erro, int tamanhoErro);

void btc_parametros_padrao(ParametrosBTC *parametros);
int btc_lado_valido(int lado);
int btc_quantizar_tom(double valor, int bits);
int btc_reconstruir_tom(int indice, int bits);

void btc_analisar_bloco(const unsigned char *imagem, int lado, int x0, int y0,
                        int n, int k, int bits, LimiarBTC limiar, BlocoBTC *bloco);

long btc_codificar(const unsigned char *imagem, int lado,
                   const ParametrosBTC *parametros, unsigned char **saida,
                   EstatisticasBTC *estatisticas, char *erro, int tam_erro);

long btc_decodificar(const unsigned char *dados, size_t tamanho,
                    unsigned char **imagem, int *lado, char *erro, int tam_erro);

#endif
