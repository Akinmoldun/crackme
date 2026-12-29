CC      ?= gcc
CFLAGS  ?= -O0 -Wall -Wextra -fno-stack-protector -no-pie
LDFLAGS ?= -no-pie

all: crackme5
	strip --strip-all crackme5

crackme5: spoilers/crackme5.c spoilers/bytecode.h
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

strip: all

clean:
	rm -f crackme5

.PHONY: all strip clean
