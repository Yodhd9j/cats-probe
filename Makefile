SDK    := $(shell xcrun --sdk iphoneos --show-sdk-path)
CC     := $(shell xcrun --sdk iphoneos -f clang)
CFLAGS := -arch arm64 -isysroot $(SDK) -miphoneos-version-min=15.0 -O2 -Wall -Wextra -std=c11
LDFLAGS := -dynamiclib -install_name @rpath/cats_damage_probe.dylib

all: cats_damage_probe.dylib

cats_damage_probe.dylib: probe.c config.h
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ probe.c

clean:
	rm -f cats_damage_probe.dylib

.PHONY: all clean
