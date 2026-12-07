CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -Wpedantic -O2 -Iinclude
LDLIBS ?= -lm

APP_SOURCES := $(wildcard src/*.c)
CORE_SOURCES := $(filter-out src/Stu_main.c,$(APP_SOURCES))

.PHONY: all test run clean

all: build/shield_mc.exe build/module_tests.exe

build:
	mkdir -p build

build/shield_mc.exe: $(APP_SOURCES) include/shield.h | build
	$(CC) $(CFLAGS) $(APP_SOURCES) -o $@ $(LDLIBS)

build/module_tests.exe: tests/module_tests.c $(CORE_SOURCES) include/shield.h | build
	$(CC) $(CFLAGS) tests/module_tests.c $(CORE_SOURCES) -o $@ $(LDLIBS)

test: build/module_tests.exe
	./build/module_tests.exe

run: build/shield_mc.exe
	./build/shield_mc.exe --auto

clean:
	rm -rf build
