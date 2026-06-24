CC=gcc
CFLAGS=-c -Wall -g
OBJ_FILES=main.o process_util.o history.o

all: program run
run: program
	./program
program: $(OBJ_FILES)
	$(CC) $(OBJ_FILES) -o $@
main.o: main.c status_util.h file_util.h process_util.h history.h
	$(CC) $(CFLAGS) $< -o $@
process_util.o: process_util.c process_util.h status_util.h file_util.h
	$(CC) $(CFLAGS) $< -o $@
history.o: history.c history.h file_util.h
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -rf *.o program
