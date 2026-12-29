CC      ?= gcc
CFLAGS  ?= -O0 -Wall -Wextra -fno-stack-protector -no-pie
LDFLAGS ?= -no-pie

all: crackme3
	strip --strip-all crackme3

crackme3: spoilers/crackme3.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

strip: all

clean:
	rm -f crackme3

.PHONY: all strip clean
