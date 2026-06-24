CC=gcc
CFLAGS=-c -Wall -g
OBJ_FILES=main_test.o instruction_writer.o

all: run
run: test_program
	$(MAKE) -C .. program
	./test_program
test_program: $(OBJ_FILES)
	$(CC) $(OBJ_FILES) -o $@
main_test.o: main_test.c instruction_writer.h ../file_util.h
	$(CC) $(CFLAGS) $< -o $@
instruction_writer.o: instruction_writer.c instruction_writer.h
	$(CC) $(CFLAGS) $< -o $@
clean:
	rm -rf *.o  test_program *.bin *.out
