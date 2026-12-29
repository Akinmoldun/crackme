CC      ?= gcc
CFLAGS  ?= -O0 -Wall -Wextra -fno-stack-protector -no-pie
LDFLAGS ?= -no-pie

all: crackme1

crackme1: spoilers/crackme1.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Level 1 stays unstripped on purpose: it is the "read the symbols" level.
strip: crackme1
	@echo "level1: kept unstripped on purpose"

clean:
	rm -f crackme1

.PHONY: all strip clean
