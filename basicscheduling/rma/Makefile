
CC=gcc
CFLAGS=-I.


rma: rma.c
	$(CC) $(CFLAGS) -o rma rma.c

.PHONY: rma test1 test2 test3 test1verbose test2verbose test3verbose

test1: rma
	@echo "running test1"
	@./rma test1/tasks

test1verbose: rma
	@echo "running test1 (verbose)"
	@./rma test1/tasks -verbose

test2: rma
	@echo "running test2"
	@./rma test2/tasks_bad 

test3: rma
	@echo "running test3"
	@./rma test3/tasks_miss

test3verbose: rma
	@echo "running test3 (verbose)"
	@./rma test3/tasks_miss -verbose
