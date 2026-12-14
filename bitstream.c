// Aluno: Gustavo Menezes Lima Marques
// Matricula: 20261045050140
// Avaliacao 04: Trabalho final
// 04.505.23 - 2026.2 - Prof. Daniel Ferreira
// Compilador: gcc 15.2.0 - 16ubuntu1
#include <stdlib.h>
#include "lib/bitstream.h"

Bitstream *abrir_bitstream(const char *nome_arquivo, char modo) {
    Bitstream *bs = (Bitstream *)malloc(sizeof(Bitstream));
    if (!bs) {
        return NULL;
    }

    if (modo == 'w') {
        bs->arquivo = fopen(nome_arquivo, "wb");
    } else if (modo == 'r') {
        bs->arquivo = fopen(nome_arquivo, "rb");
    } else {
        free(bs);
        return NULL;
    }

    if (!bs->arquivo) {
        free(bs);
        return NULL;
    }

    bs->buffer = 0;
    bs->contador_bits = 0;
    bs->modo = modo;

    return bs;
}

void escrever_bit(Bitstream *bs, int bit) {
    bs->buffer = (unsigned char)((bs->buffer << 1) | (bit & 1));
    bs->contador_bits++;

    if (bs->contador_bits == 8) {
        fwrite(&bs->buffer, sizeof(unsigned char), 1, bs->arquivo);
        bs->buffer = 0;
        bs->contador_bits = 0;
    }
}

void escrever_bits(Bitstream *bs, unsigned int valor, int quantidade_bits) {
    for (int i = quantidade_bits - 1; i >= 0; i--) {
        int bit = (int)((valor >> i) & 1u);
        escrever_bit(bs, bit);
    }
}

int ler_bit(Bitstream *bs) {
    if (bs->contador_bits == 0) {
        if (fread(&bs->buffer, sizeof(unsigned char), 1, bs->arquivo) != 1) {
            return -1;
        }
        bs->contador_bits = 8;
    }

    bs->contador_bits--;
    int bit = (bs->buffer >> bs->contador_bits) & 1;
    return bit;
}

unsigned int ler_bits(Bitstream *bs, int quantidade_bits) {
    unsigned int valor = 0;

    for (int i = 0; i < quantidade_bits; i++) {
        int bit = ler_bit(bs);
        if (bit == -1) {
            break;
        }
        valor = (valor << 1) | (unsigned int)bit;
    }

    return valor;
}

void fechar_bitstream(Bitstream *bs) {
    if (!bs) {
        return;
    }

    if (bs->modo == 'w' && bs->contador_bits > 0) {
        bs->buffer = (unsigned char)(bs->buffer << (8 - bs->contador_bits));
        fwrite(&bs->buffer, sizeof(unsigned char), 1, bs->arquivo);
    }

    fclose(bs->arquivo);
    free(bs);
}