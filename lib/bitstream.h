// Aluno: Gustavo Menezes Lima Marques
// Matricula: 20261045050140
// Avaliacao 04: Trabalho final
// 04.505.23 - 2026.2 - Prof. Daniel Ferreira
// Compilador: gcc 15.2.0 - 16ubuntu1
#ifndef BITSTREAM_H
#define BITSTREAM_H

#include <stdio.h>
#include <stddef.h>

typedef struct {
    FILE *arquivo;
    unsigned char buffer;
    int contador_bits;
    char modo;
} Bitstream;

typedef struct {
    unsigned char *dados;
    size_t tamanho;
    size_t capacidade;
    unsigned char buffer;
    int bits;
} EscritorBits;

typedef struct {
    const unsigned char *dados;
    size_t tamanho;
    size_t pos;
    unsigned char buffer;
    int bits;
    int estourou;
} LeitorBits;

Bitstream *abrir_bitstream(const char *nome_arquivo, char modo);
void escrever_bit(Bitstream *bs, int bit);
void escrever_bits(Bitstream *bs, unsigned int valor, int quantidade_bits);
int ler_bit(Bitstream *bs);
unsigned int ler_bits(Bitstream *bs, int quantidade_bits);
void fechar_bitstream(Bitstream *bs);

int eb_iniciar(EscritorBits *eb);
void eb_escrever(EscritorBits *eb, unsigned int valor, int quantidade_bits);
void eb_liberar(EscritorBits *eb);

void lb_iniciar(LeitorBits *lb, const unsigned char *dados, size_t tamanho);
unsigned int lb_ler(LeitorBits *lb, int quantidade_bits);

#endif