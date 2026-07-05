out = out
src = src
lib = $(src)/lib

$(out)/evsend: $(src)/main.c $(lib)/esd_args.c
	$(CC) -o $@ $^