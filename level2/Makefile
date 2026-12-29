CC      ?= gcc
CFLAGS  ?= -O0 -Wall -Wextra -fno-stack-protector -no-pie
LDFLAGS ?= -no-pie

all: crackme2
	strip --strip-all crackme2

crackme2: spoilers/crackme2.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

strip: all

clean:
	rm -f crackme2

.PHONY: all strip clean
