out = out
src = src
lib = $(src)/lib
CC = gcc

$(out)/evsend: $(src)/main.c $(lib)/esd_args.c
	$(CC) -o $@ $^