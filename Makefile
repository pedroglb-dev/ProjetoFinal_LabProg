all: encoder decoder avaliador

encoder: encoder.c arvore.c btc.c codec.c pgm.c bitstream.c
	gcc -Wall -Ilib -o encoder encoder.c arvore.c btc.c codec.c pgm.c bitstream.c -lm

decoder: decoder.c btcdec.c btc.c arvore.c codec.c pgm.c bitstream.c
	gcc -Wall -Ilib -o decoder decoder.c btcdec.c btc.c arvore.c codec.c pgm.c bitstream.c -lm

avaliador: avaliador.c pgm.c
	gcc -Wall -Ilib -o avaliador avaliador.c pgm.c -lm

clean:
	rm -f encoder decoder avaliador