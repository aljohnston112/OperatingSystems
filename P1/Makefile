CC=gcc
CFLAGS=-c -Wall -g
OBJ_FILES=main.o microputer.o

all: program
all_runs: run1 run2 run3
run1: program
	./$< inp1.dat out1.asm
run2: program
	./$< inp2.dat out2.asm
run3: program
	./$< inp3.dat out3.asm
program: $(OBJ_FILES)
	$(CC) $(OBJ_FILES) -o $@
main.o: main.c instructions.h microputer.h
	$(CC) $(CFLAGS) $< -o $@
microputer.o: microputer.c microputer.h instructions.h
	$(CC) $(CFLAGS) $< -o $@
clean:
	rm -rf *.o program out*.asm

test_program:
	$(MAKE) -C tests test_program
test_all:
	$(MAKE) -C tests all
clean_test:
	$(MAKE) -C tests clean

all_programs: program test_program
clean_all: clean clean_test