FCFS scheduler

Files:
- fcfs.c — source code
- Makefile — build and test targets
- test1/tasks — input for the example test

Usage

1) Compile:

make fcfs

2) Run test1 (equivalent to running the program with the test1/tasks file):

make test1
# or directly
./fcfs test1/tasks

3) Run verbose:

make test1verbose
# or
./fcfs test1/tasks -verbose
