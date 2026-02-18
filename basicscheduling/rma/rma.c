#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>

#define MAX_LINE_SIZE 256
#define MAX_NB_OF_TASKS 32
#define MAX_TASK_NAME_SIZE 32

#define ADMISSION 0
#define RUNNABLE 1
#define RUNNING 2
#define TERMINATED 3
#define VERBOSE_OPTION "-verbose"

int verbose = 0;

typedef struct task {
  /* Initial elements */
  char name[MAX_TASK_NAME_SIZE];
  unsigned int totalOfComputations;     // Execution time (C)
  unsigned int arrivalDate;             // First release (offset)
  unsigned int period;                  // Period (T)

  /* Used by scheduler */
  unsigned int state;
  unsigned int computationsDone;        // Exec done in current job
  unsigned int nextRelease;             // Next release time for this task
  unsigned int deadline;                // Absolute deadline for current job
} task;

char * states[] = {"admission", "runnable", "running", "terminated"};

char * getStateString(int state) {
  return states[state];
}

// Utilities for hyperperiod
static unsigned int gcd_u(unsigned int a, unsigned int b) {
  while (b != 0) {
    unsigned int t = a % b;
    a = b;
    b = t;
  }
  return a == 0 ? 1 : a;
}

static unsigned int lcm_u(unsigned int a, unsigned int b) {
  if (a == 0 || b == 0) return 0;
  return (a / gcd_u(a, b)) * b;
}

static unsigned int computeHyperperiod(task tasks[], int n) {
  unsigned int h = (n > 0) ? tasks[0].period : 0;
  for (int i = 1; i < n; i++) {
    h = lcm_u(h, tasks[i].period);
  }
  return h;
}

/* Returns the number of tasks that still have to be run, */
/* that is, all tasks which still have computations to perform */
int hasTasksToSchedule(task tasks[], int nbOfTasks) {
  int total = 0;
  int i;

  for(i=0; i<nbOfTasks; i++) {
    if (tasks[i].state != TERMINATED) {
      total ++;
    }
  }
  return total;
}


/* Returns the index of the selected task */
/* Return -1 if no task could be selected */
int  FCFS(task tasks[], int nbOfTasks, int currentTime) {
  int i;

  // First admit task if currentTime >= arrivalTime
  for(i=0; i<nbOfTasks; i++) {
    if (tasks[i].state == ADMISSION) {
      if (tasks[i].arrivalDate == currentTime) {
        tasks[i].state = RUNNABLE;
      }
    }
  }

  // Is a task running? Has that running tasks finished its computations?
  //   If yes, put it in terminated state
  //   If no, continue this task
  for(i=0; i<nbOfTasks; i++) {
    if (tasks[i].state == RUNNING) {
      if (tasks[i].computationsDone == tasks[i].totalOfComputations) {
        tasks[i].state = TERMINATED;
        break;
      } else {
        /* Select this task */
        tasks[i].computationsDone ++;
        return i;
      }
    }
  }

  // Otherwise, select a new runnable task
 // check if next task is the lower arrival time
 //

  int earliestArrival = 999999; // high value
  int selectedTask = -1;

  for(i=0; i<nbOfTasks; i++) {
    if (tasks[i].state == RUNNABLE && tasks[i].arrivalDate < earliestArrival) {
        earliestArrival = tasks[i].arrivalDate;
        selectedTask = i;
    }
  }

  if (selectedTask != -1) {
    if (tasks[selectedTask].computationsDone < tasks[selectedTask].totalOfComputations) {
        tasks[selectedTask].computationsDone ++;
        tasks[selectedTask].state = RUNNING;
        return selectedTask;
      }
    }


  // No task could be selected
  return -1;
}

// Non-preemptive Rate-Monotonic (fixed priority by shortest period)
int RMA(task tasks[], int nbOfTasks, int currentTime) {
  int i;

  // deadline check and periodic releases
  for (i = 0; i < nbOfTasks; i++) {
    // Deadline miss if task not completed by its absolute deadline
    if (tasks[i].deadline == (unsigned int)currentTime) {
      if ((tasks[i].state == RUNNING || tasks[i].state == RUNNABLE) &&
          tasks[i].computationsDone < tasks[i].totalOfComputations) {
        printf("Deadline miss at time %d: %s (deadline %u)\n",
               currentTime, tasks[i].name, tasks[i].deadline);
      }
    }

    // Periodic release: make task runnable when its period comes
    if (tasks[i].nextRelease == (unsigned int)currentTime) {
      if (tasks[i].state == ADMISSION) {
        tasks[i].computationsDone = 0; 
      }
      if (tasks[i].state != RUNNING) {
        tasks[i].state = RUNNABLE;
      }
      tasks[i].deadline = currentTime + tasks[i].period;
      tasks[i].nextRelease += tasks[i].period;
    }
  }

  // Continue running
  for (i = 0; i < nbOfTasks; i++) {
    if (tasks[i].state == RUNNING) {
      tasks[i].computationsDone++;
      if (tasks[i].computationsDone >= tasks[i].totalOfComputations) {
        tasks[i].computationsDone = 0;
        tasks[i].state = ADMISSION;
      }
      return i;
    }
  }

  // Select RUNNABLE with shortest period (bigger priority)
  int selected = -1;
  for (i = 0; i < nbOfTasks; i++) {
    if (tasks[i].state == RUNNABLE) {
      if (selected == -1 || tasks[i].period < tasks[selected].period) {
        selected = i;
      }
    }
  }

  if (selected != -1) {
    tasks[selected].state = RUNNING;
    tasks[selected].computationsDone++;
    if (tasks[selected].computationsDone >= tasks[selected].totalOfComputations) {
      tasks[selected].computationsDone = 0;
      tasks[selected].state = ADMISSION;
    }
    return selected;
  }

   //Idle
  return -1;
}


void printTasks(task tasks[], int nbOfTasks) {
  int i;
  if (verbose) {
    for(i=0; i<nbOfTasks; i++) {
      printf("Task: %s  T:%u C:%u nextRel:%u deadline:%u state:%s  comp:%u\n",
        tasks[i].name,
        tasks[i].period,
        tasks[i].totalOfComputations,
        tasks[i].nextRelease,
        tasks[i].deadline,
        getStateString(tasks[i].state),
        tasks[i].computationsDone
      );
    }
  }
}


int main(int argc, char *argv[]){
  char line [MAX_LINE_SIZE]; /* or other suitable maximum line size */
  task tasks[MAX_NB_OF_TASKS];
  int nbOfTasks = 0;
  int time = 0;
  int taskIndex;

  /* reading arguments */
  if (argc < 2) {
    printf("Missing arguments: schedule <input file> [-verbose]\n");
    exit(1);
  }

  /* Checking for the presence of the verbose option */
  if (argc > 2) {
    if (strcmp(argv[2], VERBOSE_OPTION) == 0) {
      verbose = 1;
    }
  }


  /**** Reading the task file, and storing into a struct ****/
  FILE *file = fopen (argv[1], "r" );
  if (file == NULL) {
    perror(argv[1]);
    return -1;
  }

  /* Reading the file line by line */
  if (verbose) {printf("Loading file of tasks\n");}

  while (fgets(line, sizeof line, file) != NULL ) {
    if (line[0] == '#' || line[0] == '\n') continue; // skip comments/blank

    // Format: TaskID Period ExecutionTime ArrivalTime
    unsigned int period, execTime, arrival;
    char name[MAX_TASK_NAME_SIZE];
    if (sscanf(line, "%31s %u %u %u", name, &period, &execTime, &arrival) != 4) {
      continue; // skip malformed lines
    }

    strncpy(tasks[nbOfTasks].name, name, MAX_TASK_NAME_SIZE-1);
    tasks[nbOfTasks].name[MAX_TASK_NAME_SIZE-1] = '\0';
    tasks[nbOfTasks].period = period;
    tasks[nbOfTasks].totalOfComputations = execTime; // use existing field as C
    tasks[nbOfTasks].arrivalDate = arrival;

    tasks[nbOfTasks].state = ADMISSION;
    tasks[nbOfTasks].computationsDone = 0;
    tasks[nbOfTasks].nextRelease = arrival;
    tasks[nbOfTasks].deadline = arrival + period;

    nbOfTasks ++;
  }
  fclose(file);

  if (verbose) {
    printf("%d tasks loaded\n\n", nbOfTasks);
  }

  /* schedulability check: necessary condition sum(Ci/Ti) <= 1 */
  double utilization = 0.0;
  for (int i = 0; i < nbOfTasks; i++) {
    if (tasks[i].period == 0) {
      fprintf(stderr, "Invalid period for task %s\n", tasks[i].name);
      return 1;
    }
    utilization += (double)tasks[i].totalOfComputations / (double)tasks[i].period;
  }
  if (utilization > 1.0) {
    fprintf(stderr, "System not schedulable: total utilization = %.3f > 1.0\n", utilization);
    return 1;
  }

  /**** Scheduling the set of tasks ****/
  if (verbose) {
    printf("Scheduling the set of tasks (non-preemptive RMA)\n");
  }

  // Simulate for one hyperperiod starting at min arrival
  unsigned int hyper = computeHyperperiod(tasks, nbOfTasks);
  unsigned int minArrival = UINT_MAX, maxArrival = 0;
  for (int i = 0; i < nbOfTasks; i++) {
    if (tasks[i].arrivalDate < minArrival) minArrival = tasks[i].arrivalDate;
    if (tasks[i].arrivalDate > maxArrival) maxArrival = tasks[i].arrivalDate;
  }
  unsigned int endTime = maxArrival + hyper; // cover a full hyperperiod after latest offset

  for (time = 0; time < (int)endTime; time++) {
    printTasks(tasks, nbOfTasks);
    taskIndex = RMA(tasks, nbOfTasks, time);
    if (taskIndex >= 0) {
      printf("Time %d: %s\n", time,  tasks[taskIndex].name);
    } else {
      printf("Time %d: no task to schedule\n", time);
    }
  }

  /**** That's all folks ****/
  printTasks(tasks, nbOfTasks);
  if (verbose) {
    printf("Simulated %u units of time (hyperperiod)\n", endTime);
  }
  return 0;
}
