CC=gcc
CFLAGS=-I.

fcfs: fcfs.c
	$(CC) $(CFLAGS) -o fcfs fcfs.c

run:
	./fcfs test1/tasks

runverbose:
	./fcfs test1/tasks -verbose

.PHONY: run runverbose test1 test1verbose

test1: fcfs
	@echo "running test1"
	@./fcfs test1/tasks

test1verbose: fcfs
	@echo "running test1 (verbose)"
	@./fcfs test1/tasks -verbose