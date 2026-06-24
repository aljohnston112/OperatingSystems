CC=gcc
CFLAGS=-c -Wall -g
OBJ_FILES=main.o process.o fifo.o sjf.o rr.o mlfq.o
all: run
run: program
	./program input1.txt
program: $(OBJ_FILES)
	$(CC) $(OBJ_FILES) -o $@
	rm $(OBJ_FILES)
main.o: main.c file_util.h process.h status_util.h fifo.h sjf.h rr.h mlfq.h
	$(CC) $(CFLAGS) $< -o $@
process.o: process.c process.h
	$(CC) $(CFLAGS) $< -o $@
fifo.o: fifo.c fifo.h
	$(CC) $(CFLAGS) $< -o $@
	$(CC) $(CFLAGS) $< -o $@
sjf.o: sjf.c sjf.h
	$(CC) $(CFLAGS) $< -o $@
rr.o: rr.c rr.h
	$(CC) $(CFLAGS) $< -o $@
mlfq.o: mlfq.c mlfq.h
	$(CC) $(CFLAGS) $< -o $@
clean:
	rm program