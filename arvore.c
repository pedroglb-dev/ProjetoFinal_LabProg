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

#define DECISAO_DIVIDIR 4

typedef struct {
    long long d[BTC_NUM_MODOS];
    double j;
    double bitsTotal;
    long long distTotal;
    int decisao;
} No;

typedef struct {
    int n;
    int blocosPorLado;
    No *nos;
} Nivel;

typedef struct {
    double soma[NUM_CLASSES][BTC_NUM_MODOS];
    long cont[NUM_CLASSES][BTC_NUM_MODOS];
    double somaDividir[NUM_CLASSES];
    long contDividir[NUM_CLASSES];
} Calibracao;

typedef struct {
    double folha[NUM_CLASSES][BTC_NUM_MODOS];
    double dividir[NUM_CLASSES];
} Estimativas;

static int montarNiveis(const unsigned char *imagem, int lado, const ParametrosBTC *p,
                        int bits, Nivel *niveis, int quantidadeNiveis){
    for(int i = 0; i < quantidadeNiveis; i++){
        int n = p->bloco_max >> i;
        int nb = lado / n;

        niveis[i].n = n;
        niveis[i].blocosPorLado = nb;
        niveis[i].nos = calloc((size_t)nb * nb, sizeof(No));
        if(niveis[i].nos == NULL){
            return -1;
        }
        for(int by = 0; by < nb; by++){
            for(int bx = 0; bx < nb; bx++){
                No *no = &niveis[i].nos[by * nb + bx];

                for(int modo = 0; modo < BTC_NUM_MODOS; modo++){
                    BlocoBTC bloco;

                    if(!modoValido(n, modo)){
                        continue;
                    }
                    btc_analisar_bloco(imagem, lado, bx * n, by * n, n,
                                       resolucaoDoModo(n, modo), bits, p->limiar, &bloco);
                    no->d[modo] = bloco.dist;
                }
            }
        }
    }
    return 0;
}

static void liberarNiveis(Nivel *niveis, int quantidadeNiveis){
    for(int i = 0; i < quantidadeNiveis; i++){
        free(niveis[i].nos);
    }
}

static void estimativasIniciais(Estimativas *est, int bits){
    for(int classe = 0; classe < NUM_CLASSES; classe++){
        int n = 2 << classe;

        est->dividir[classe] = 1.0;
        for(int modo = 0; modo < BTC_NUM_MODOS; modo++){
            int k = resolucaoDoModo(n, modo);

            est->folha[classe][modo] = modo == 0 ? 2.0 + 0.7 * bits
                                                 : 3.0 + 1.4 * bits + 0.7 * k * k;
        }
    }
}

static void recalibrar(Estimativas *est, const Calibracao *cal){
    for(int classe = 0; classe < NUM_CLASSES; classe++){
        for(int modo = 0; modo < BTC_NUM_MODOS; modo++){
            if(cal->cont[classe][modo] >= 3){
                est->folha[classe][modo] = cal->soma[classe][modo] / (double)cal->cont[classe][modo];
            }
        }
        if(cal->contDividir[classe] >= 3){
            est->dividir[classe] = cal->somaDividir[classe] / (double)cal->contDividir[classe];
        }
    }
}

static void escolherFolha(No *no, int n, const Estimativas *est, double lambda){
    int classe = classeDoBloco(n);
    int melhor = -1;
    double melhorJ = 0.0;

    for(int modo = 0; modo < BTC_NUM_MODOS; modo++){
        if(!modoValido(n, modo)){
            continue;
        }
        double j = (double)no->d[modo] + lambda * est->folha[classe][modo];

        if(melhor < 0 || j < melhorJ){
            melhorJ = j;
            melhor = modo;
        }
    }
    no->j = melhorJ;
    no->bitsTotal = est->folha[classe][melhor];
    no->distTotal = no->d[melhor];
    no->decisao = melhor;
}

static void avaliarDivisao(No *no, No *filhos[4], int classe, const Estimativas *est, double lambda){
    double bitsDividir = est->dividir[classe];
    double jDividir = 0.0;
    long long distDividir = 0;

    for(int i = 0; i < 4; i++){
        bitsDividir += filhos[i]->bitsTotal;
        jDividir += filhos[i]->j;
        distDividir += filhos[i]->distTotal;
    }
    jDividir += lambda * est->dividir[classe];
    if(jDividir < no->j){
        no->j = jDividir;
        no->bitsTotal = bitsDividir;
        no->distTotal = distDividir;
        no->decisao = DECISAO_DIVIDIR;
    }
}

static double podar(Nivel *niveis, int quantidadeNiveis, const Estimativas *est, double lambda,
                    long long *sseTotal){
    double bitsTotal = 0.0;
    long long sse = 0;

    for(int i = quantidadeNiveis - 1; i >= 0; i--){
        int nb = niveis[i].blocosPorLado;
        int n = niveis[i].n;

        for(int by = 0; by < nb; by++){
            for(int bx = 0; bx < nb; bx++){
                No *no = &niveis[i].nos[by * nb + bx];

                escolherFolha(no, n, est, lambda);
                if(i < quantidadeNiveis - 1){
                    int nbf = niveis[i + 1].blocosPorLado;
                    No *primeiro = &niveis[i + 1].nos[(2 * by) * nbf + 2 * bx];
                    No *filhos[4] = {primeiro, primeiro + 1, primeiro + nbf, primeiro + nbf + 1};

                    avaliarDivisao(no, filhos, classeDoBloco(n), est, lambda);
                }
            }
        }
    }
    for(int i = 0; i < niveis[0].blocosPorLado * niveis[0].blocosPorLado; i++){
        bitsTotal += niveis[0].nos[i].bitsTotal;
        sse += niveis[0].nos[i].distTotal;
    }
    *sseTotal = sse;
    return bitsTotal;
}

static int buscarLambda(Nivel *niveis, int quantidadeNiveis, const Estimativas *est,
                        double limiteBits, double *lambdaSaida){
    double baixo = 1e-3;
    double alto = 1e9;
    long long sse;

    if(podar(niveis, quantidadeNiveis, est, baixo, &sse) <= limiteBits){
        *lambdaSaida = baixo;
        return 0;
    }
    if(podar(niveis, quantidadeNiveis, est, alto, &sse) > limiteBits){
        return -1;
    }
    for(int i = 0; i < 50; i++){
        double meio = sqrt(baixo * alto);

        if(podar(niveis, quantidadeNiveis, est, meio, &sse) <= limiteBits){
            alto = meio;
        }else{
            baixo = meio;
        }
    }
    *lambdaSaida = alto;
    return 0;
}

#define MAX_RODADAS 7

typedef struct {
    Codec *rc;
    Modelos *modelos;
    const unsigned char *imagem;
    int lado;
    int bits;
    LimiarBTC limiar;
    Nivel *niveis;
    int quantidadeNiveis;
    Calibracao *cal;
    long folhas[BTC_NUM_MODOS];
} ContextoEmissao;

static void emitirNo(ContextoEmissao *ctx, int nivel, int by, int bx){
    Nivel *nv = &ctx->niveis[nivel];
    No *no = &nv->nos[by * nv->blocosPorLado + bx];
    int n = nv->n;
    int classe = classeDoBloco(n);
    double custoAntes = ctx->rc->custo_bits;

    if(nivel < ctx->quantidadeNiveis - 1){
        rc_bit(ctx->rc, &ctx->modelos->dividir[classe], no->decisao == DECISAO_DIVIDIR);
    }
    if(no->decisao == DECISAO_DIVIDIR){
        ctx->cal->somaDividir[classe] += ctx->rc->custo_bits - custoAntes;
        ctx->cal->contDividir[classe]++;
        for(int dy = 0; dy < 2; dy++){
            for(int dx = 0; dx < 2; dx++){
                emitirNo(ctx, nivel + 1, 2 * by + dy, 2 * bx + dx);
            }
        }
        return;
    }

    BlocoBTC bloco;
    int modo = no->decisao;

    btc_analisar_bloco(ctx->imagem, ctx->lado, bx * n, by * n, n,
                       resolucaoDoModo(n, modo), ctx->bits, ctx->limiar, &bloco);
    codecFolha(ctx->rc, ctx->modelos, n, &modo, &bloco.aq, &bloco.bq, bloco.p);
    ctx->folhas[modo]++;
    ctx->cal->soma[classe][modo] += ctx->rc->custo_bits - custoAntes;
    ctx->cal->cont[classe][modo]++;
}

static long emitirArvore(const unsigned char *imagem, int lado, const ParametrosBTC *p,
                         int bits, Nivel *niveis, int quantidadeNiveis, Calibracao *cal,
                         long folhas[BTC_NUM_MODOS], unsigned char **fluxo){
    Codec rc;
    Modelos *modelos = malloc(sizeof(*modelos));
    ContextoEmissao ctx = {0};
    int blocosPorLado = niveis[0].blocosPorLado;
    long tamanho;

    if(modelos == NULL || rc_iniciar_codificador(&rc) != 0){
        free(modelos);
        return -1;
    }
    iniciarModelos(modelos, bits);
    memset(cal, 0, sizeof(*cal));
    ctx.rc = &rc;
    ctx.modelos = modelos;
    ctx.imagem = imagem;
    ctx.lado = lado;
    ctx.bits = bits;
    ctx.limiar = p->limiar;
    ctx.niveis = niveis;
    ctx.quantidadeNiveis = quantidadeNiveis;
    ctx.cal = cal;

    for(int i = 0; i < blocosPorLado * blocosPorLado; i++){
        emitirNo(&ctx, 0, i / blocosPorLado, i % blocosPorLado);
    }
    tamanho = (long)rc_finalizar(&rc);
    memcpy(folhas, ctx.folhas, sizeof(ctx.folhas));
    *fluxo = rc.saida;
    free(modelos);
    return tamanho;
}

static long montarSaida(unsigned char *fluxo, long tamanhoFluxo, const ParametrosBTC *p, int lado,
                        int bits, unsigned char **saida){
    EscritorBits cabecalho;
    long bytes = tamanhoFluxo + BTC_TAM_CABECALHO;
    unsigned char *total;

    if(eb_iniciar(&cabecalho) != 0){
        return -1;
    }
    btc_escrever_cabecalho(&cabecalho, lado, log2Inteiro(p->bloco_max), log2Inteiro(p->bloco_min), bits, 1);
    total = malloc(bytes);
    if(total == NULL){
        eb_liberar(&cabecalho);
        return -1;
    }
    memcpy(total, cabecalho.dados, BTC_TAM_CABECALHO);
    memcpy(total + BTC_TAM_CABECALHO, fluxo, tamanhoFluxo);
    eb_liberar(&cabecalho);
    *saida = total;
    return bytes;
}

long arvore_codificar(const unsigned char *imagem, int lado, const ParametrosBTC *p,
                                unsigned char **saida, EstatisticasBTC *est, char *erro, int tamanhoErro){
    int quantidadeNiveis = log2Inteiro(p->bloco_max) - log2Inteiro(p->bloco_min) + 1;
    int bitsInicial = p->bits_tom > 0 ? p->bits_tom : 3;
    int bitsFinal = p->bits_tom > 0 ? p->bits_tom : 8;
    double limiteTotal = 0.0;
    unsigned char *melhorFluxo = NULL;
    long melhorTamanho = -1;
    long long melhorSse = 0;
    int melhorBits = 0;
    double melhorLambda = 0.0;
    long melhorFolhas[BTC_NUM_MODOS] = {0};
    Nivel niveis[5];

    limiteTotal = floor(p->bpp_alvo * (double)lado * lado / 8.0 + 1e-9) * 8.0;

    for(int bits = bitsInicial; bits <= bitsFinal; bits++){
        Estimativas estimativas;
        Calibracao cal;
        double alvo = limiteTotal;

        memset(niveis, 0, sizeof(niveis));
        if(montarNiveis(imagem, lado, p, bits, niveis, quantidadeNiveis) != 0){
            liberarNiveis(niveis, quantidadeNiveis);
            free(melhorFluxo);
            btc_escrever_erro(erro, tamanhoErro, "memoria insuficiente");
            return -1;
        }
        estimativasIniciais(&estimativas, bits);

        for(int rodada = 0; rodada < MAX_RODADAS; rodada++){
            double lambda;
            long long sse;
            unsigned char *fluxo = NULL;
            long folhas[BTC_NUM_MODOS];
            long tamanho;
            double bitsReais;

            if(buscarLambda(niveis, quantidadeNiveis, &estimativas,
                                             alvo - 8.0 * BTC_TAM_CABECALHO, &lambda) != 0){
                break;
            }
            podar(niveis, quantidadeNiveis, &estimativas, lambda, &sse);
            tamanho = emitirArvore(imagem, lado, p, bits, niveis, quantidadeNiveis, &cal, folhas, &fluxo);
            if(tamanho < 0){
                liberarNiveis(niveis, quantidadeNiveis);
                free(melhorFluxo);
                btc_escrever_erro(erro, tamanhoErro, "memoria insuficiente");
                return -1;
            }

            bitsReais = 8.0 * (double)(tamanho + BTC_TAM_CABECALHO);
            if(bitsReais <= limiteTotal && (melhorTamanho < 0 || sse < melhorSse)){
                free(melhorFluxo);
                melhorFluxo = fluxo;
                fluxo = NULL;
                melhorTamanho = tamanho;
                melhorSse = sse;
                melhorBits = bits;
                melhorLambda = lambda;
                memcpy(melhorFolhas, folhas, sizeof(folhas));
            }
            free(fluxo);

            if(bitsReais <= limiteTotal && bitsReais >= 0.997 * limiteTotal){
                break;
            }
            recalibrar(&estimativas, &cal);
            if(rodada >= 1 || bitsReais > limiteTotal){
                alvo *= limiteTotal / bitsReais * (bitsReais > limiteTotal ? 0.9995 : 1.0);
            }
        }
        liberarNiveis(niveis, quantidadeNiveis);
    }

    if(melhorTamanho < 0){
        btc_escrever_erro(erro, tamanhoErro, "bpp alvo impossivel de atingir com estes parametros");
        return -1;
    }

    long bytes = montarSaida(melhorFluxo, melhorTamanho, p, lado, melhorBits, saida);

    free(melhorFluxo);
    if(bytes < 0){
        btc_escrever_erro(erro, tamanhoErro, "memoria insuficiente");
        return -1;
    }
    if(est != NULL){
        btc_preencher_estatisticas(est, melhorBits, melhorLambda, bytes, melhorSse, lado, melhorFolhas);
    }
    return bytes;
}
