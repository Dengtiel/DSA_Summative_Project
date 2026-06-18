CC     = gcc
CFLAGS = -Wall -Wextra -g

all: huffman_compress

huffman_compress: huffman_compress.c
	$(CC) $(CFLAGS) -o huffman_compress huffman_compress.c

clean:
	rm -f huffman_compress.exe telemetry.huff telemetry_restored.txt telemetry.txt
