CC ?= cc
CFLAGS ?= -O2 -std=c11 -Wall -Wextra -Wpedantic -Werror
PYTHON ?= python3
CORE = src/motor.c src/pi.c
HEADERS = src/motor.h src/pi.h

.PHONY: all test data report
all: test

build:
	mkdir -p build

build/motor: $(CORE) src/experiment.c $(HEADERS) | build
	$(CC) $(CFLAGS) -Isrc $(CORE) src/experiment.c -lm -o $@

build/unit: $(CORE) tests/unit.c $(HEADERS) | build
	$(CC) $(CFLAGS) -Isrc $(CORE) tests/unit.c -lm -o $@

data: build/motor
	./build/motor trace > build/trace.csv
	./build/motor sweep > build/sweep.csv

test: build/unit data
	./build/unit
	$(PYTHON) tests/check.py
	$(PYTHON) tests/reference.py

report: test
	mkdir -p results
	cp build/sweep.csv results/sweep.csv
	$(PYTHON) tools/plot.py
