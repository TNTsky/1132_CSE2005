#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <queue>
#include <string>
#include <tuple>
#include <vector>
using namespace std;
#define PROCESS_NUM 10

struct Process {
    int pid;
    int arrival_time;
    int burst_time;
    int priority;

    int remaining_time;
};

vector<Process> all_processes;
vector<Process> ready_queue;
// store (PID, start_time, end_time)
vector<tuple<int, int, int>> gantt_chart;

void printGanttChart(void) {
    int last_pid = 0, now;
    int context_switches = 0;
    for (auto& p : gantt_chart) {
        if (last_pid != get<0>(p)) {
            context_switches++;
            last_pid = get<0>(p);
        }
    }
    // sort gantt_chart by PID and start time
    sort(gantt_chart.begin(), gantt_chart.end(),
         [](const tuple<int, int, int>& a, const tuple<int, int, int>& b) {
             if (get<0>(a) == get<0>(b))
                 return get<1>(a) < get<1>(b);
             return get<0>(a) < get<0>(b);
         });
    int max_end_time = 0;
    for (const auto& entry : gantt_chart) {
        max_end_time = max(max_end_time, get<2>(entry));
    }
    // print time header
    cout << "PID\t";
    for (int i = 0; i <= max_end_time + 5; i += 5) {
        if (i)
            cout << setw(5) << i;
        else
            cout << i;
    }
    // print Gantt chart
    last_pid = 0;
    for (auto& entry : gantt_chart) {
        int pid = get<0>(entry);
        int start_time = get<1>(entry);
        int end_time = get<2>(entry);
        if (last_pid != pid) {
            now = 0;
            cout << "\n"
                 << pid << "\t";
        }
        while (now <= start_time) {
            if (now == all_processes[pid - 1].arrival_time)
                cout << "|";  // print the arrival time
            else
                cout << " ";
            now++;
        }
        while (now <= end_time) {
            cout << "#";
            now++;
        }
        last_pid = pid;
    }
    // calculate waiting time and turnaround time
    vector<int> TurnaroundTimes(PROCESS_NUM, 0);
    for (const auto& entry : gantt_chart) {
        int pid = get<0>(entry);
        int start_time = get<1>(entry);
        int end_time = get<2>(entry);
        TurnaroundTimes[pid - 1] = (end_time - all_processes[pid - 1].arrival_time);
    }
    vector<int> WaitingTimes = TurnaroundTimes;
    for (int i = 0; i < PROCESS_NUM; ++i) {
        WaitingTimes[i] -= all_processes[i].burst_time;
    }
    cout << "\nWaiting Time:\t\t";
    for (int i = 0; i < PROCESS_NUM; ++i) {
        cout << setw(3) << WaitingTimes[i];
        if (i < PROCESS_NUM - 1)
            cout << " + ";
    }
    cout << " = " << accumulate(WaitingTimes.begin(), WaitingTimes.end(), 0)
         << " \t Average: " << fixed << setprecision(2)
         << (double)accumulate(WaitingTimes.begin(), WaitingTimes.end(), 0) / PROCESS_NUM << "\n";

    cout << "Turnaround Time:\t";
    for (int i = 0; i < PROCESS_NUM; ++i) {
        cout << setw(3) << TurnaroundTimes[i];
        if (i < PROCESS_NUM - 1)
            cout << " + ";
    }
    cout << " = " << accumulate(TurnaroundTimes.begin(), TurnaroundTimes.end(), 0)
         << " \t Average: " << fixed << setprecision(2)
         << (double)accumulate(TurnaroundTimes.begin(), TurnaroundTimes.end(), 0) / PROCESS_NUM << "\n";
    cout << "Context Switch:\t" << context_switches - 1 << "\n";
}

void randomCreate(void) {
    srand(time(0));
    for (int i = 0; i < PROCESS_NUM; ++i) {
        Process p;
        p.pid = i + 1;                      // 1~PROCESS_NUM
        p.arrival_time = (rand() % 3) * 5;  // 0,5,10
        p.burst_time = rand() % 23 + 6;     // 6~28
        p.priority = rand() % 3 + 1;        // 1~3 (1 is highest)
        p.remaining_time = p.burst_time;    // = burst_time
        all_processes.push_back(p);
    }
}

void printAllProcesses(void) {
    cout << "PID\tArrival\tBurst\tPriority\n";
    for (const auto& p : all_processes) {
        cout << p.pid << "\t" << p.arrival_time << "\t" << p.burst_time << "\t" << p.priority << "\n";
    }
}

void SJF_preemptive(void) {
    vector<Process> temp_process = all_processes;  // clone all processes
    int current_time = 0;
    int current_pid = 0;
    int start_time, end_time;
    while (true) {
        for (int i = 0; i < temp_process.size(); i++) {
            Process& p = temp_process[i];
            if (p.arrival_time == current_time) {  // if process arrives
                ready_queue.push_back(p);          // add process to ready queue
                temp_process.erase(temp_process.begin() + i);
                i--;
            }
        }
        // no process is ready
        if (ready_queue.empty()) {
            if (temp_process.empty()) {
                break;  // all processes are completed
            }
            current_time++;
            continue;
        }
        // sort ready queue by shortest remaining time
        sort(ready_queue.begin(), ready_queue.end(), [](const Process& a, const Process& b) {
            if (a.remaining_time == b.remaining_time)
                return a.arrival_time < b.arrival_time;
            return a.remaining_time < b.remaining_time;
        });
        // if last process is not the same as the current one, update Gantt chart
        if (current_pid) {
            if (current_pid != ready_queue.front().pid) {
                gantt_chart.push_back(make_tuple(current_pid, start_time, end_time));
                start_time = current_time;
                current_pid = ready_queue.front().pid;
            }
        } else {
            start_time = current_time;
            current_pid = ready_queue.front().pid;
        }
        ready_queue.front().remaining_time--;  // execute for one time unit
        current_time++;
        end_time = current_time;
        // remove completed process
        if (ready_queue.front().remaining_time == 0)
        {
            gantt_chart.push_back(make_tuple(current_pid, start_time, end_time));
            ready_queue.erase(ready_queue.begin());
            current_pid = 0;
        }
    }
    cout << "\nPreemptive SJF scheduling :\n";
    printGanttChart();
    gantt_chart.clear();
}

void RR_Priority(void) {
    vector<Process> temp_process = all_processes;  // clone all processes
    int current_time = 0;
    int start_time, end_time;
    while (true) {
        for (int i = 0; i < temp_process.size(); i++) {
            Process& p = temp_process[i];
            if (p.arrival_time <= current_time) {  // if process arrives
                ready_queue.push_back(p);          // add process to ready queue
                temp_process.erase(temp_process.begin() + i);
            }
        }
        // no process is ready
        if (ready_queue.empty()) {
            if (temp_process.empty()) {
                break;  // all processes are completed
            }
            current_time++;
            continue;
        }
        // sort ready queue by priority
        sort(ready_queue.begin(), ready_queue.end(),
             [](const Process& a, const Process& b) {
                 return a.priority < b.priority;
             });
        // check if remaining time is less than or equal to 5
        start_time = current_time;
        if (ready_queue.front().remaining_time <= 5) {
            current_time += ready_queue.front().remaining_time;
            ready_queue.front().remaining_time = 0;
        } else {
            current_time += 5;
            ready_queue.front().remaining_time -= 5;
        }
        end_time = current_time;
        gantt_chart.push_back(make_tuple(ready_queue.front().pid, start_time, end_time));
        // if process is not completed, move it to the end of the queue
        if (ready_queue.front().remaining_time) {
            ready_queue.push_back(ready_queue.front());
        }
        ready_queue.erase(ready_queue.begin());
    }
    cout << "\nRR + priority scheduling :\n";
    printGanttChart();
    gantt_chart.clear();
}

void Multilevel_feedback_queue(void) {
    vector<Process> temp_process = all_processes;  // clone all processes
    vector<Process> Q0, Q1, Q2;
    int current_time = 0;
    int start_time, end_time;
    while (true) {
        for (int i = 0; i < temp_process.size(); i++) {
            Process& p = temp_process[i];
            if (p.arrival_time <= current_time) {
                Q0.push_back(p);
                temp_process.erase(temp_process.begin() + i);
                i--;
            }
        }
        // no process is ready
        if (Q0.empty() && Q1.empty() && Q2.empty()) {
            if (temp_process.empty()) {
                break;  // all processes are completed
            }
            current_time++;
            continue;
        }
        start_time = current_time;
        int PID = 0;
        if (!Q0.empty()) {
            // check if remaining time is less than or equal to 5
            if (Q0.front().remaining_time <= 5) {
                current_time += Q0.front().remaining_time;
                Q0.front().remaining_time = 0;
            } else {
                current_time += 5; 
                Q0.front().remaining_time -= 5;
            }
            if (Q0.front().remaining_time) {
                Q1.push_back(Q0.front());
            }
            PID = Q0.front().pid;
            Q0.erase(Q0.begin());
        } else if (!Q1.empty()) {
            // check if remaining time is less than or equal to 10
            if (Q1.front().remaining_time <= 10)
            {
                current_time += Q1.front().remaining_time;
                Q1.front().remaining_time = 0; 
            } else {
                current_time += 10;
                Q1.front().remaining_time -= 10;
            }
            if (Q1.front().remaining_time) {
                Q2.push_back(Q1.front());
            }
            PID = Q1.front().pid;
            Q1.erase(Q1.begin());
        } else {
            current_time += Q2.front().remaining_time;
            PID = Q2.front().pid;
            Q2.erase(Q2.begin());
        }
        gantt_chart.push_back(make_tuple(PID, start_time, current_time));  // add process to Gantt chart
    }
    cout << "\nMultilevel feedback queue scheduling :\n";
    printGanttChart();
    gantt_chart.clear();
}

void custom(void) {
    vector<Process> temp_process = all_processes;  // clone all processes
    int current_time = 0;
    int start_time, end_time, current_pid = 0;
    while (true) {
        for (int i = 0; i < temp_process.size(); i++) {
            Process& p = temp_process[i];
            if (p.arrival_time <= current_time) {
                ready_queue.push_back(p);
                temp_process.erase(temp_process.begin() + i);
                i--;
            }
        }
        // no process is ready
        if (ready_queue.empty()) {
            if (temp_process.empty()) {
                break;  // all processes are completed
            }
            current_time++;
            continue;
        }
        // sort ready queue by priority and waiting time
        sort(ready_queue.begin(), ready_queue.end(),
             [current_time](const Process& a, const Process& b) {
                 int waiting_time_a = (current_time - a.arrival_time) - (a.burst_time - a.remaining_time);
                 int waiting_time_b = (current_time - b.arrival_time) - (b.burst_time - b.remaining_time);
                 return 100 * a.priority / (10 + waiting_time_a) < 100 * b.priority / (10 + waiting_time_b);
             });
        // if last process is not the same as the current one, update Gantt chart
        if (current_pid) {
            if (current_pid != ready_queue.front().pid) {
                gantt_chart.push_back(make_tuple(current_pid, start_time, end_time));
                start_time = current_time;
                current_pid = ready_queue.front().pid;
            }
        } else {
            start_time = current_time;
            current_pid = ready_queue.front().pid;
        }
        ready_queue.front().remaining_time--;
        current_time++;
        end_time = current_time;
        // if process is completed, remove it and update Gantt chart
        if (ready_queue.front().remaining_time == 0) {
            gantt_chart.push_back(make_tuple(current_pid, start_time, end_time));
            ready_queue.erase(ready_queue.begin());
            current_pid = 0;
        }
    }
    cout << "\nCustom scheduling (priority/waiting time) :\n";
    printGanttChart();
    gantt_chart.clear();
}

int main() {
    randomCreate();
    printAllProcesses();
    SJF_preemptive();
    RR_Priority();
    Multilevel_feedback_queue();
    custom();
    cout << "\nPress Enter to close...";
    cin.get();
    return 0;
}