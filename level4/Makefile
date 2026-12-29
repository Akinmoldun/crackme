CC      ?= gcc
CFLAGS  ?= -O0 -Wall -Wextra -fno-stack-protector -no-pie
LDFLAGS ?= -no-pie

all: crackme4
	strip --strip-all crackme4

crackme4: spoilers/crackme4.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

strip: all

clean:
	rm -f crackme4 crackme4_patched

.PHONY: all strip clean
