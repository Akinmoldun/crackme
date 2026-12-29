# Top-level Makefile for the crackme ladder.
# Each level has its own Makefile with all/strip/clean targets.
CC     ?= gcc
LEVELS := $(sort $(wildcard level*/))

all:
	@for d in $(LEVELS); do $(MAKE) -C $$d all || exit 1; done

strip: all
	@for d in $(LEVELS); do $(MAKE) -C $$d strip || exit 1; done

clean:
	@for d in $(LEVELS); do $(MAKE) -C $$d clean || exit 1; done

.PHONY: all strip clean
