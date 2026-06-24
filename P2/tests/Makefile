CC=gcc
CFLAGS=-c -Wall -g
OBJ_FILES=main_test.o process_util.o
TEST_PROGRAMS=dummy_program zombie_program sleep_program

all: program run
program:
	$(MAKE) -C .. $@
run: test_program
	./test_program
test_program: program $(OBJ_FILES) $(TEST_PROGRAMS)
	$(CC) $(OBJ_FILES) -o $@
dummy_program: dummy_program.c
	$(CC) $(CLFAGS) $< -o $@
zombie_program: zombie_program.c
	$(CC) $(CFLAGS) $< -o $@
sleep_program: sleep_program.c
	$(CC) $(CLFAGS) $< -o $@
main_test.o: main_test.c ../process_util.h ../status_util.h ../file_util.h
	$(CC) $(CFLAGS) $< -o $@
process_util.o: ../process_util.c ../process_util.h ../status_util.h ../file_util.h
	$(CC) $(CFLAGS) $< -o $@
clean:
	rm -rf *.o  test_program dummy_program zombie_program sleep_program test_output*.txt *.bin