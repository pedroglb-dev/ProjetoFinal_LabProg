/*********************************************************/
/* Aluno: Francisco Gabriel dos Santos Vieira            */
/* Matricula: 20261045050639                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao MinGW-W64 x86_64-ucrt-posix-seh*/
/*********************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "btc.h"
#include "codec.h"
#include "bitstream.h"

static int potenciaDeDois(int valor){
    return valor > 0 && (valor & (valor - 1)) == 0;
}

void btc_escrever_erro(char *erro, int tamanho, const char *mensagem){
    if(erro != NULL && tamanho > 0){
        strncpy(erro, mensagem, tamanho - 1);
        erro[tamanho - 1] = '\0';
    }
}

static double calcularPsnr(double mse){
    return mse > 0 ? 10.0 * log10(255.0 * 255.0 / mse) : 99.0;
}

void btc_parametros_padrao(ParametrosBTC *parametros){
    parametros->modo = BTC_MODO_ADAPTATIVO;
    parametros->bloco_min = 2;
    parametros->bloco_max = 16;
    parametros->bits_tom = 0;
    parametros->limiar = BTC_LIMIAR_OTIMO;
    parametros->bpp_alvo = 1.0;
    parametros->lambda = 0.0;
}

int btc_lado_valido(int lado){
    return lado == 128 || lado == 256 || lado == 512 || lado == 1024;
}

int btc_quantizar_tom(double valor, int bits){
    int niveis = (1 << bits) - 1;
    int indice = (int)floor(valor * niveis / 255.0 + 0.5);

    if(indice < 0){
        indice = 0;
    }
    if(indice > niveis){
        indice = niveis;
    }
    return indice;
}

int btc_reconstruir_tom(int indice, int bits){
    int niveis = (1 << bits) - 1;

    return (indice * 255 + niveis / 2) / niveis;
}

static int compararLongs(const void *x, const void *y){
    long a = *(const long *)x;
    long b = *(const long *)y;

    return (a > b) - (a < b);
}

static long limiarOtimo(const long *soma, int quantidadeCelulas, long total){
    long ordenado[BTC_MAX_PIXELS];
    long prefixo = 0;
    long limite;
    double melhorScore = -1.0;

    memcpy(ordenado, soma, sizeof(long) * quantidadeCelulas);
    qsort(ordenado, quantidadeCelulas, sizeof(long), compararLongs);
    limite = ordenado[0];

    for(int t = 1; t < quantidadeCelulas; t++){
        prefixo += ordenado[t - 1];
        if(ordenado[t - 1] == ordenado[t]){
            continue;
        }
        double baixo = (double)prefixo;
        double alto = (double)(total - prefixo);
        double score = baixo * baixo / t + alto * alto / (quantidadeCelulas - t);

        if(score > melhorScore){
            melhorScore = score;
            limite = ordenado[t];
        }
    }
    return limite;
}

void btc_analisar_bloco(const unsigned char *imagem, int lado, int x0, int y0,
                        int n, int k, int bits, LimiarBTC limiar, BlocoBTC *bloco){
    int s = n / k;
    int quantidadeCelulas = k * k;
    int m = n * n;
    int s2 = s * s;
    long soma[BTC_MAX_PIXELS] = {0};
    long total = 0;
    long soma1 = 0;
    int q = 0;

    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            int valor = imagem[(y0 + i) * lado + (x0 + j)];
            soma[(i / s) * k + (j / s)] += valor;
            total += valor;
        }
    }

    if(limiar == BTC_LIMIAR_MEDIA || quantidadeCelulas == 1){
        for(int c = 0; c < quantidadeCelulas; c++){
            bloco->p[c] = soma[c] * m >= total * s2;
        }
    }else{
        long limite = limiarOtimo(soma, quantidadeCelulas, total);

        for(int c = 0; c < quantidadeCelulas; c++){
            bloco->p[c] = soma[c] >= limite;
        }
    }

    for(int c = 0; c < quantidadeCelulas; c++){
        if(bloco->p[c]){
            q++;
            soma1 += soma[c];
        }
    }

    bloco->n = n;
    bloco->k = k;
    bloco->q = q;
    if(q == quantidadeCelulas){
        bloco->uniforme = 1;
        bloco->aq = btc_quantizar_tom((double)total / m, bits);
        bloco->bq = bloco->aq;
    }else{
        int quantidade1 = q * s2;
        int quantidade0 = m - quantidade1;

        bloco->uniforme = 0;
        bloco->aq = btc_quantizar_tom((double)soma1 / quantidade1, bits);
        bloco->bq = btc_quantizar_tom((double)(total - soma1) / quantidade0, bits);
    }
    bloco->a = btc_reconstruir_tom(bloco->aq, bits);
    bloco->b = btc_reconstruir_tom(bloco->bq, bits);

    bloco->dist = 0;
    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            int valor = imagem[(y0 + i) * lado + (x0 + j)];
            int reconstruido = bloco->p[(i / s) * k + (j / s)] ? bloco->a : bloco->b;

            bloco->dist += (long long)(valor - reconstruido) * (valor - reconstruido);
        }
    }
}

void btc_escrever_cabecalho(EscritorBits *eb, int lado, int lgMax, int lgMin,
                              int bitsTom, int adaptativo){
    eb_escrever(eb, (unsigned)log2Inteiro(lado), 4);
    eb_escrever(eb, (unsigned)lgMax, 4);
    eb_escrever(eb, 0u, 1);
    eb_escrever(eb, (unsigned)adaptativo, 1);
    eb_escrever(eb, (unsigned)(bitsTom - 1), 3);
    eb_escrever(eb, (unsigned)lgMin, 3);
}

void btc_preencher_estatisticas(EstatisticasBTC *est, int bits, double lambda, long bytes,
                                  long long sse, int lado, const long *folhas){
    memset(est, 0, sizeof(*est));
    est->bits_tom = bits;
    est->lambda = lambda;
    est->bytes = bytes;
    est->mse = (double)sse / ((double)lado * lado);
    est->psnr = calcularPsnr(est->mse);
    if(folhas != NULL){
        memcpy(est->folhas, folhas, sizeof(est->folhas));
    }
}

long btc_codificar(const unsigned char *imagem, int lado, const ParametrosBTC *parametros,
                   unsigned char **saida, EstatisticasBTC *estatisticas, char *erro, int tamanhoErro){
    ParametrosBTC p = *parametros;

    if(!btc_lado_valido(lado)){
        btc_escrever_erro(erro, tamanhoErro, "lado da imagem deve ser 128, 256, 512 ou 1024");
        return -1;
    }
    if(p.bits_tom < 0 || p.bits_tom > 8){
        btc_escrever_erro(erro, tamanhoErro, "bits dos tons deve estar entre 1 e 8");
        return -1;
    }
    if(!potenciaDeDois(p.bloco_min) || !potenciaDeDois(p.bloco_max) || p.bloco_min < 2 ||
       p.bloco_max > BTC_MAX_LADO_BLOCO || p.bloco_min > p.bloco_max){
        btc_escrever_erro(erro, tamanhoErro, "blocos: potencias de 2 com 2 <= min <= max <= 16");
        return -1;
    }
    if(p.bpp_alvo <= 0.0){
        btc_escrever_erro(erro, tamanhoErro, "informe um --bpp positivo");
        return -1;
    }
    return arvore_codificar(imagem, lado, &p, saida, estatisticas, erro, tamanhoErro);
}
