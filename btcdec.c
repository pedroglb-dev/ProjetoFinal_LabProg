/*********************************************************/
/* Aluno: Francisco Gabriel dos Santos Vieira            */
/* Matricula: 20261045050639                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao MinGW-W64 x86_64-ucrt-posix-seh*/
/*********************************************************/
#include <stdlib.h>
#include <string.h>
#include "btc.h"
#include "codec.h"

typedef struct {
    Codec rc;
    Modelos *modelos;
    unsigned char *imagem;
    int lado;
    int bits;
    int blocoMin;
} ContextoDecodificacao;

static void pintarFolha(ContextoDecodificacao *d, int x0, int y0, int n, int k,
                        int aq, int bq, const unsigned char *mapa){
    int s = n / k;
    int a = btc_reconstruir_tom(aq, d->bits);
    int b = btc_reconstruir_tom(bq, d->bits);

    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            d->imagem[(y0 + i) * d->lado + x0 + j] = mapa[(i / s) * k + (j / s)] ? a : b;
        }
    }
}

static int limitar(int valor, int maximo){
    if(valor < 0){
        return 0;
    }
    return valor > maximo ? maximo : valor;
}

static void decodificarNo(ContextoDecodificacao *d, int x0, int y0, int n){
    int classe = classeDoBloco(n);

    if(n > d->blocoMin && rc_bit(&d->rc, &d->modelos->dividir[classe], 0)){
        int metade = n / 2;

        decodificarNo(d, x0, y0, metade);
        decodificarNo(d, x0 + metade, y0, metade);
        decodificarNo(d, x0, y0 + metade, metade);
        decodificarNo(d, x0 + metade, y0 + metade, metade);
        return;
    }

    int modo = 0, aq = 0, bq = 0, k;
    int maximo = (1 << d->bits) - 1;
    unsigned char mapa[BTC_MAX_PIXELS] = {0};

    codecFolha(&d->rc, d->modelos, n, &modo, &aq, &bq, mapa);
    aq = limitar(aq, maximo);
    bq = limitar(bq, maximo);
    if(modo == BTC_FOLHA_UNIFORME){
        mapa[0] = 1;
        k = 1;
    }else{
        k = resolucaoDoModo(n, modo);
        if(k < 1){
            k = 1;
        }
    }
    pintarFolha(d, x0, y0, n, k, aq, bq, mapa);
}


static int arvore_decodificar(const unsigned char *dados, size_t tamanho, unsigned char *pixels,
                       int lado, int bits, int lgMin, int lgMax){
    ContextoDecodificacao d;
    int n = 1 << lgMax;

    d.modelos = malloc(sizeof(*d.modelos));
    if(d.modelos == NULL){
        return -1;
    }
    iniciarModelos(d.modelos, bits);
    rc_iniciar_decodificador(&d.rc, dados + BTC_TAM_CABECALHO, tamanho - BTC_TAM_CABECALHO);
    d.imagem = pixels;
    d.lado = lado;
    d.bits = bits;
    d.blocoMin = 1 << lgMin;
    for(int y = 0; y < lado; y += n){
        for(int x = 0; x < lado; x += n){
            decodificarNo(&d, x, y, n);
        }
    }
    free(d.modelos);
    return 0;
}

static int decodificarBasico(LeitorBits *lb, unsigned char *pixels, int lado, int n, int bits){
    unsigned char mapa[BTC_MAX_PIXELS];

    for(int y = 0; y < lado; y += n){
        for(int x = 0; x < lado; x += n){
            int a = btc_reconstruir_tom((int)lb_ler(lb, bits), bits);
            int b = btc_reconstruir_tom((int)lb_ler(lb, bits), bits);

            for(int i = 0; i < n * n; i++){
                mapa[i] = (unsigned char)lb_ler(lb, 1);
            }
            for(int i = 0; i < n; i++){
                for(int j = 0; j < n; j++){
                    pixels[(y + i) * lado + x + j] = mapa[i * n + j] ? a : b;
                }
            }
        }
    }
    return lb->estourou ? -1 : 0;
}

long btc_decodificar(const unsigned char *dados, size_t tamanho, unsigned char **imagem,
                     int *lado, char *erro, int tamanhoErro){
    LeitorBits lb;
    unsigned char *pixels;

    if(tamanho < BTC_TAM_CABECALHO){
        btc_escrever_erro(erro, tamanhoErro, "arquivo menor que o cabecalho");
        return -1;
    }
    lb_iniciar(&lb, dados, tamanho);
    int lgLado = (int)lb_ler(&lb, 4);
    int lgMax = (int)lb_ler(&lb, 4);
    lb_ler(&lb, 1);
    int adaptativo = (int)lb_ler(&lb, 1);
    int bits = (int)lb_ler(&lb, 3) + 1;
    int lgMin = (int)lb_ler(&lb, 3);

    *lado = 1 << lgLado;
    if(!btc_lado_valido(*lado) || lgMax < lgMin || lgMax > 4){
        btc_escrever_erro(erro, tamanhoErro, "cabecalho invalido");
        return -1;
    }
    int n = 1 << lgMax;

    pixels = malloc((size_t)(*lado) * (*lado));
    if(pixels == NULL){
        btc_escrever_erro(erro, tamanhoErro, "memoria insuficiente");
        return -1;
    }

    if(!adaptativo){
        if(decodificarBasico(&lb, pixels, *lado, n, bits) != 0){
            free(pixels);
            btc_escrever_erro(erro, tamanhoErro, "bitstream truncado");
            return -1;
        }
    }else if(arvore_decodificar(dados, tamanho, pixels, *lado, bits, lgMin, lgMax) != 0){
        free(pixels);
        btc_escrever_erro(erro, tamanhoErro, "memoria insuficiente");
        return -1;
    }
    *imagem = pixels;
    return (long)(*lado);
}
