out = out
src = src
lib = $(src)/lib
CC = gcc

# sudo systemctl stop evsend.service && make && sudo systemctl start evsend.service

all: $(out)/evsend $(out)/volume

$(out)/evsend: $(src)/main.c $(lib)/esd_args.c
	$(CC) -o $@ $^

$(out)/volume: $(src)/volume.c  $(lib)/esd_args.c
	$(CC) -o $@ $^