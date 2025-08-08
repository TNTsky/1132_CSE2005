# CPU Scheduling Algorithms

This program implements four CPU scheduling algorithms, simulating the execution of ten processes, and outputs the Gantt chart, waiting time, turnaround time, and the number of context switches.

## Implemented Algorithms

1. **Preemptive SJF Scheduling**
2. **Round Robin + Non-preemptive Priority Scheduling**
3. **Multilevel Feedback Queue Scheduling**
4. **Custom Algorithm: Priority-Waiting Time Balanced Scheduling**

   * Sorting rule: `priority / (10 + waiting_time)`

---

## Program Implementation

First, determining the containers used to store process data and the necessary functions to facilitate code implementation.

### Data Structures

* **`struct Process {}`**:
  A structure used to store process information such as `ID`, `burst time`, `arrival time`, and `priority`.
  (I added `remaining time` to help with later usage.)

* **`vector<Process> all_process`**:
  Stores all process data and is not modified during scheduling.

* **`vector<Process> ready_queue`**:
  Processes that have arrived will be placed here and wait for further handling by the scheduler.

* **`vector<tuple<int, int, int>> gantt_chart`**:
  Stores all execution segments during scheduling, each represented as (`PID`, `start time`, `end time`), making it easy to print and analyze later.

### Functions

* **`void randomCreate(void)`**:
  Used to generate random process data.

* **`void printAllProcesses(void)`**:
  Prints out the generated process information.

* **`void printGanttChart(void)`**:
  After scheduling, this function outputs the Gantt chart, waiting times, turnaround times, and number of context switches.

### Scheduling Procedure

1. Create a `vector<Process> temp` to store processes that haven’t arrived yet.
2. As `current_time` increases, check if any processes have arrived. If so, move them from `temp` to `ready_queue`.
3. (Key point) Apply different sorting rules to the `ready_queue` depending on the selected scheduling algorithm.
4. Take the first process in the sorted queue, run it for a specified duration, and if it's not finished, push it back to the `ready_queue`.
5. At the same time, store the ( PID, start_time, end_time ) to the `gantt_chart`.
6. When `temp` and `ready_queue` are both empty, scheduling is complete.

### Custom Scheduling Algorithm

* This algorithm uses both `priority` and `waiting_time` to determine scheduling order.
* Processes with a smaller value of `priority / (10 + waiting_time)` are scheduled first.
* It is preemptive.

#### Advantages

* It does not rely on future knowledge like `burst_time`, making it more realistic.
* Compared to **Preemptive SJF scheduling**, it avoids starvation caused by excessively long `burst_time`.
* Compared to **RR + priority scheduling**, it also prioritizes based on importance, but replaces Round Robin with a waiting-time-aware approach, which helps reduce waiting time, turnaround time, and context switch count.
