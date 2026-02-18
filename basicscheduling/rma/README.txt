RMA scheduler

Files:
- rma.c — source code
- Makefile — build and per-test targets
- test1/tasks, test2/tasks_bad, test3/tasks_miss — example inputs

Usage

1) Compile:

make rma

2) Run a specific test:

make test1
# or
./rma test1/tasks

make test2
# or
./rma test2/tasks_bad

make test3
# or
./rma test3/tasks_miss

Verbose mode:

N - [1,3]
make testNverbose
# or
./rma testN/tasks -verbose




