/*********************************************************/
/* Aluno: Francisco Gabriel dos Santos Vieira            */
/* Matricula: 20261045050639                             */
/* Avaliacao 04: Trabalho Final                          */
/* 04.505.23 - 2026.2 - Prof. Daniel Ferreira            */
/* Compilador: gcc versao MinGW-W64 x86_64-ucrt-posix-seh*/
/*********************************************************/
#ifndef CODEC_H
#define CODEC_H

#include <stddef.h>
#include "btc.h"

typedef struct {
    unsigned short p0;
    unsigned char n;
} Modelo;

typedef struct {
    int decodificando;
    unsigned long long low;
    unsigned int range;
    unsigned char cache;
    unsigned long long cache_size;
    unsigned char *saida;
    size_t saida_tam;
    size_t saida_cap;
    size_t emitidos;
    double custo_bits;
    const unsigned char *entrada;
    size_t entrada_tam;
    size_t entrada_pos;
    unsigned int codigo;
} Codec;

void modelo_iniciar(Modelo *m);
int rc_iniciar_codificador(Codec *c);
void rc_iniciar_decodificador(Codec *c, const unsigned char *dados, size_t tam);
int rc_bit(Codec *c, Modelo *m, int bit);
int rc_bit_direto(Codec *c, int bit);
size_t rc_finalizar(Codec *c);
void rc_liberar(Codec *c);

#define MAX_EXPOENTE 9
#define NUM_CLASSES 4

typedef struct {
    Modelo prefixo[MAX_EXPOENTE + 1];
    Modelo mantissa[MAX_EXPOENTE + 1];
} ModeloInteiro;

typedef struct {
    Modelo dividir[NUM_CLASSES];
    Modelo temMapa[NUM_CLASSES];
    Modelo mapaCompleto[NUM_CLASSES];
    Modelo mapaMetade[NUM_CLASSES];
    ModeloInteiro tomUniforme[NUM_CLASSES];
    ModeloInteiro tomBaixo[NUM_CLASSES];
    ModeloInteiro tomDiferenca[NUM_CLASSES];
    Modelo mapa[4][81];
    int ultimoBaixo;
} Modelos;

int log2Inteiro(int valor);
int classeDoBloco(int n);
int resolucaoDoModo(int n, int modo);
int modoValido(int n, int modo);
void iniciarModelos(Modelos *modelos, int bits);
void codecFolha(Codec *rc, Modelos *modelos, int n, int *modo, int *aq, int *bq, unsigned char *mapa);

#endif
