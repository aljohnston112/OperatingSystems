CC=gcc
CFLAGS=-c -Wall -g -pthread
OBJ_FILES=main.o clinic.o

NUMBER_OF_PATIENTS=1000
NUMBER_OF_CHAIRS=2
MAX_WAIT_IN_MILLISECONDS=10

all: run
run: program
	./program \
    $(NUMBER_OF_PATIENTS) \
    $(NUMBER_OF_CHAIRS)  \
    $(MAX_WAIT_IN_MILLISECONDS)
program: $(OBJ_FILES)
	$(CC) $(OBJ_FILES) -o $@
	rm $(OBJ_FILES)
main.o: main.c file_util.h status_util.h clinic.h
	$(CC) $(CFLAGS) $< -o $@
clinic.o: clinic.c file_util.h status_util.h
	$(CC) $(CFLAGS) $< -o $@
clean:
	rm program
