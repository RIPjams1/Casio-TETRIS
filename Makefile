SDK ?= $(HOME)/casio-dev/sdk
CROSS ?= $(HOME)/casio-dev/toolchain/bin/sh-elf-
FLAGS = -Os -Wall -Wextra -mb -m4a-nofpu -mhitachi -nostdlib -I$(SDK)/include -ffunction-sections -fdata-sections

CTETRIS.g3a: build/casio_tetris.bin
	$(SDK)/bin/mkg3a -n basic:"Casio Tetris" -n internal:@CTETRIS -i uns:build/icon.bmp -i sel:build/focus.bmp $< $@

build/casio_tetris.bin: casio_tetris.c build/font.h
	$(CROSS)gcc $(FLAGS) -Ibuild $< -T$(SDK)/toolchain/prizm.x -L$(SDK)/lib -Wl,-static,-gc-sections,-Map=build/casio_tetris.map -lc -lfxcg -lgcc -o $@

build/font.h: art.py
	mkdir -p build
	python3 art.py

.PHONY: test
test: build/font.h
	cc -std=c11 -Wall -Wextra -Ibuild -fsanitize=undefined,bounds test.c -o build/test
	build/test
