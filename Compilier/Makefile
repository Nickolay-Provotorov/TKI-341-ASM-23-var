NASM ?= nasm
LD ?= ld

.PHONY: all demo test clean
all: compiler

compiler: compiler.asm lexer.inc parser.inc codegen.inc runtime.asm
	$(NASM) -f elf32 compiler.asm -o compiler.o
	$(LD) -m elf_i386 compiler.o -o compiler

demo: compiler
	./compiler test.myl output.asm
	$(NASM) -f elf32 output.asm -o output.o
	$(LD) -m elf_i386 output.o -o output
	./output

test: compiler
	python3 tests/test_compiler.py

clean:
	rm -f compiler compiler.o output output.o output.asm
