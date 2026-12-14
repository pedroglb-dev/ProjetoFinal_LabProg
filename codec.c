/*********************************************************/
/* Aluno: Francisco Gabriel dos Santos Vieira            */
/* Matricula: 20261045050639                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao MinGW-W64 x86_64-ucrt-posix-seh*/
/*********************************************************/
#include <stdlib.h>
#include <math.h>
#include "codec.h"

#define LIMITE_ADAPTACAO 30
#define TOPO (1u << 24)

void modelo_iniciar(Modelo *m){
    m->p0 = 32768;
    m->n = 0;
}

static void atualizar(Modelo *m, int bit){
    int alvo = bit ? 0 : 65535;
    int p = (int)m->p0;

    p += (alvo - p) / ((int)m->n + 2);
    if(p < 64){
        p = 64;
    }
    if(p > 65535 - 64){
        p = 65535 - 64;
    }
    m->p0 = (unsigned short)p;
    if(m->n < LIMITE_ADAPTACAO){
        m->n++;
    }
}

int rc_iniciar_codificador(Codec *c){
    c->decodificando = 0;
    c->low = 0;
    c->range = 0xFFFFFFFFu;
    c->cache = 0;
    c->cache_size = 1;
    c->saida_cap = 65536;
    c->saida_tam = 0;
    c->emitidos = 0;
    c->custo_bits = 0.0;
    c->saida = malloc(c->saida_cap);
    return c->saida == NULL ? -1 : 0;
}

static void emitir(Codec *c, unsigned char byte){
    if(c->emitidos++ == 0){
        return;
    }
    if(c->saida_tam == c->saida_cap){
        unsigned char *novo = realloc(c->saida, c->saida_cap * 2);

        if(novo == NULL){
            return;
        }
        c->saida = novo;
        c->saida_cap *= 2;
    }
    c->saida[c->saida_tam++] = byte;
}

static void deslocarLow(Codec *c){
    if((unsigned int)c->low < 0xFF000000u || (c->low >> 32) != 0){
        unsigned char temp = c->cache;

        do{
            emitir(c, (unsigned char)(temp + (unsigned char)(c->low >> 32)));
            temp = 0xFF;
        }while(--c->cache_size != 0);
        c->cache = (unsigned char)((c->low >> 24) & 0xFF);
    }
    c->cache_size++;
    c->low = (c->low & 0x00FFFFFFu) << 8;
}

static unsigned char proximoByte(Codec *c){
    if(c->entrada_pos < c->entrada_tam){
        return c->entrada[c->entrada_pos++];
    }
    c->entrada_pos++;
    return 0;
}

void rc_iniciar_decodificador(Codec *c, const unsigned char *dados, size_t tam){
    c->decodificando = 1;
    c->entrada = dados;
    c->entrada_tam = tam;
    c->entrada_pos = 0;
    c->range = 0xFFFFFFFFu;
    c->codigo = 0;
    for(int i = 0; i < 4; i++){
        c->codigo = (c->codigo << 8) | proximoByte(c);
    }
}

int rc_bit(Codec *c, Modelo *m, int bit){
    unsigned int limite = (c->range >> 16) * m->p0;

    if(c->decodificando){
        if(c->codigo < limite){
            c->range = limite;
            bit = 0;
        }else{
            c->codigo -= limite;
            c->range -= limite;
            bit = 1;
        }
        while(c->range < TOPO){
            c->range <<= 8;
            c->codigo = (c->codigo << 8) | proximoByte(c);
        }
    }else{
        c->custo_bits -= log2((bit ? 65536.0 - m->p0 : (double)m->p0) / 65536.0);
        if(bit == 0){
            c->range = limite;
        }else{
            c->low += limite;
            c->range -= limite;
        }
        while(c->range < TOPO){
            c->range <<= 8;
            deslocarLow(c);
        }
    }
    atualizar(m, bit);
    return bit;
}

int rc_bit_direto(Codec *c, int bit){
    c->range >>= 1;
    if(c->decodificando){
        if(c->codigo >= c->range){
            c->codigo -= c->range;
            bit = 1;
        }else{
            bit = 0;
        }
        while(c->range < TOPO){
            c->range <<= 8;
            c->codigo = (c->codigo << 8) | proximoByte(c);
        }
    }else{
        c->custo_bits += 1.0;
        if(bit){
            c->low += c->range;
        }
        while(c->range < TOPO){
            c->range <<= 8;
            deslocarLow(c);
        }
    }
    return bit;
}

size_t rc_finalizar(Codec *c){
    for(int i = 0; i < 5; i++){
        deslocarLow(c);
    }
    while(c->saida_tam > 0 && c->saida[c->saida_tam - 1] == 0){
        c->saida_tam--;
    }
    return c->saida_tam;
}

void rc_liberar(Codec *c){
    free(c->saida);
    c->saida = NULL;
}

int log2Inteiro(int valor){
    int log = 0;

    while(valor > 1){
        valor >>= 1;
        log++;
    }
    return log;
}

int classeDoBloco(int n){
    return log2Inteiro(n) - 1;
}

int resolucaoDoModo(int n, int modo){
    if(modo == BTC_FOLHA_UNIFORME){
        return 1;
    }
    if(modo == BTC_FOLHA_MAPA_COMPLETO){
        return n;
    }
    if(modo == BTC_FOLHA_MAPA_METADE){
        return n / 2;
    }
    return n / 4;
}

int modoValido(int n, int modo){
    if(modo == BTC_FOLHA_MAPA_COMPLETO){
        return n <= BTC_MAX_LADO_BLOCO;
    }
    if(modo == BTC_FOLHA_MAPA_METADE){
        return n >= 4;
    }
    if(modo == BTC_FOLHA_MAPA_QUARTO){
        return n >= 8;
    }
    return 1;
}

void iniciarModelos(Modelos *modelos, int bits){
    Modelo *vetor = (Modelo *)modelos;
    size_t total = offsetof(Modelos, ultimoBaixo) / sizeof(Modelo);

    for(size_t i = 0; i < total; i++){
        modelo_iniciar(&vetor[i]);
    }
    modelos->ultimoBaixo = 1 << (bits - 1);
}

static unsigned zigzag(int valor){
    return valor >= 0 ? (unsigned)valor * 2u : (unsigned)(-valor) * 2u - 1u;
}

static int desfazerZigzag(unsigned valor){
    return (valor & 1u) ? -(int)((valor + 1u) / 2u) : (int)(valor / 2u);
}

static unsigned codecInteiro(Codec *rc, ModeloInteiro *modelo, unsigned valor){
    int decodificando = rc->decodificando;
    unsigned mais1 = valor + 1u;
    int expoenteEntrada = 0;
    int expoente = 0;
    unsigned resultado = 1u;

    if(!decodificando){
        while((mais1 >> (expoenteEntrada + 1)) != 0){
            expoenteEntrada++;
        }
    }
    while(expoente < MAX_EXPOENTE){
        int bit = rc_bit(rc, &modelo->prefixo[expoente], decodificando ? 0 : expoenteEntrada > expoente);

        if(!bit){
            break;
        }
        expoente++;
    }
    for(int i = expoente - 1; i >= 0; i--){
        int entrada = decodificando ? 0 : (int)((mais1 >> i) & 1u);
        int bit = (i == expoente - 1) ? rc_bit(rc, &modelo->mantissa[expoente], entrada)
                                      : rc_bit_direto(rc, entrada);

        resultado = (resultado << 1) | (unsigned)bit;
    }
    return resultado - 1u;
}

static int contextoMapa(const unsigned char *mapa, int k, int linha, int coluna){
    int oeste = coluna > 0 ? mapa[linha * k + coluna - 1] : 2;
    int norte = linha > 0 ? mapa[(linha - 1) * k + coluna] : 2;
    int noroeste = (linha > 0 && coluna > 0) ? mapa[(linha - 1) * k + coluna - 1] : 2;
    int nordeste = (linha > 0 && coluna < k - 1) ? mapa[(linha - 1) * k + coluna + 1] : 2;

    return ((oeste * 3 + norte) * 3 + noroeste) * 3 + nordeste;
}

static int indiceResolucao(int k){
    int indice = log2Inteiro(k) - 1;

    if(indice < 0){
        return 0;
    }
    return indice > 3 ? 3 : indice;
}

void codecFolha(Codec *rc, Modelos *modelos, int n, int *modo, int *aq, int *bq, unsigned char *mapa){
    int decodificando = rc->decodificando;
    int classe = classeDoBloco(n);
    int temMapa = rc_bit(rc, &modelos->temMapa[classe], decodificando ? 0 : *modo != BTC_FOLHA_UNIFORME);
    unsigned valor;

    if(!temMapa){
        *modo = BTC_FOLHA_UNIFORME;
        valor = codecInteiro(rc, &modelos->tomUniforme[classe],
                             decodificando ? 0 : zigzag(*aq - modelos->ultimoBaixo));
        *aq = modelos->ultimoBaixo + desfazerZigzag(valor);
        *bq = *aq;
        modelos->ultimoBaixo = *aq;
        return;
    }

    if(rc_bit(rc, &modelos->mapaCompleto[classe], decodificando ? 0 : *modo == BTC_FOLHA_MAPA_COMPLETO)){
        *modo = BTC_FOLHA_MAPA_COMPLETO;
    }else if(rc_bit(rc, &modelos->mapaMetade[classe], decodificando ? 0 : *modo == BTC_FOLHA_MAPA_METADE)){
        *modo = BTC_FOLHA_MAPA_METADE;
    }else{
        *modo = BTC_FOLHA_MAPA_QUARTO;
    }

    valor = codecInteiro(rc, &modelos->tomBaixo[classe],
                         decodificando ? 0 : zigzag(*bq - modelos->ultimoBaixo));
    *bq = modelos->ultimoBaixo + desfazerZigzag(valor);
    valor = codecInteiro(rc, &modelos->tomDiferenca[classe], decodificando ? 0 : (unsigned)(*aq - *bq));
    *aq = *bq + (int)valor;
    modelos->ultimoBaixo = *bq;

    int k = resolucaoDoModo(n, *modo);

    for(int linha = 0; linha < k; linha++){
        for(int coluna = 0; coluna < k; coluna++){
            int contexto = contextoMapa(mapa, k, linha, coluna);

            mapa[linha * k + coluna] = (unsigned char)rc_bit(rc, &modelos->mapa[indiceResolucao(k)][contexto],
                                                             decodificando ? 0 : mapa[linha * k + coluna]);
        }
    }
}
