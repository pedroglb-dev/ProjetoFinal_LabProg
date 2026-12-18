all: encoder.e decoder.e avaliador.e

encoder.e: encoder.c arvore.c btc.c codec.c pgm.c bitstream.c
	gcc -Wall -Ilib -o encoder.e encoder.c arvore.c btc.c codec.c pgm.c bitstream.c -lm

decoder.e: decoder.c btcdec.c btc.c arvore.c codec.c pgm.c bitstream.c
	gcc -Wall -Ilib -o decoder.e decoder.c btcdec.c btc.c arvore.c codec.c pgm.c bitstream.c -lm

avaliador.e: avaliador.c pgm.c
	gcc -Wall -Ilib -o avaliador.e avaliador.c pgm.c -lm

clean:
	rm -f encoder.e decoder.e avaliador.e
