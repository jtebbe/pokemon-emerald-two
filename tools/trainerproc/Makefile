.PHONY: all clean check

CFLAGS := -Wall -O2

SRCS := main.c

ifeq ($(OS),Windows_NT)
EXE := .exe
else
EXE :=
endif

all: trainerproc$(EXE)
	@:

check: trainerproc$(EXE)
	python3 test_frontiermons.py

trainerproc$(EXE): $(SRCS) ../../src/data/frontiermons_data.h ../../src/data/frontiertrainers_data.h
	$(CC) $(CFLAGS) $(SRCS) -o $@ $(LDFLAGS)

clean:
	$(RM) trainerproc$(EXE)
