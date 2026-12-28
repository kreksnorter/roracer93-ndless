# Ndless SDK must be installed and its bin directory on PATH.
CC_NDLESS := nspire-gcc
LD_NDLESS := nspire-ld
CFLAGS_NDLESS := -O3 -marm -std=gnu99 -Wall -Wextra
HOST_CC ?= cc
.PHONY: all host clean test
all: RoRacer93.tns
racer.nd.o: racer.c racer.h
	$(CC_NDLESS) $(CFLAGS_NDLESS) -c $< -o $@
nspire_main.nd.o: nspire_main.c racer.h
	$(CC_NDLESS) $(CFLAGS_NDLESS) -c $< -o $@
RoRacer93.elf: racer.nd.o nspire_main.nd.o
	$(LD_NDLESS) $^ -o $@ -lSDL -lm
RoRacer93.tns: RoRacer93.elf
	genzehn --input $< --output $@.zehn --name "RoRacer93"
	make-prg $@.zehn $@
	rm -f $@.zehn
host: host_test
host_test: racer.c racer.h host_test.c
	$(HOST_CC) -O2 -std=c99 -Wall -Wextra racer.c host_test.c -lm -o $@
test: host_test
	./host_test 300
clean:
	rm -f *.nd.o *.elf *.zehn *.tns host_test *.ppm
