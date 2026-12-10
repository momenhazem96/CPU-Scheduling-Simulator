// برنامج بسيط يجرّب الخوارزميات في الـ console من غير Qt
#include <iostream>
#include "scheduler.h"

void printResult(const char* name, const Result& r) {
    std::cout << "\n=== " << name << " ===\n";
    if (!r.error.empty()) { std::cout << "ERROR: " << r.error << "\n"; return; }
    std::cout << "Gantt: ";
    for (const GanttSlice& s : r.gantt) {
        if (s.pid == -1) std::cout << "[idle " << s.start << "-" << s.end << "] ";
        else             std::cout << "[P" << s.pid << " " << s.start << "-" << s.end << "] ";
    }
    std::cout << "\nPID  AT  BT  CT  TAT  WT\n";
    for (const Process& p : r.processes) {
        std::cout << "P" << p.pid << "   " << p.arrival << "   " << p.burst << "   "
                  << p.completion << "   " << p.turnaround << "    " << p.waiting << "\n";
    }
    std::cout << "Average WT = " << r.avgWaiting << " | Average TAT = " << r.avgTurnaround << "\n";
}

int main() {
    // pid, arrival, burst, priority
    std::vector<Process> procs = { {1, 0, 5, 2}, {2, 1, 3, 1}, {3, 2, 1, 3}, {4, 3, 2, 2} };

    printResult("FCFS", fcfs(procs));
    printResult("SJF", sjf(procs));
    printResult("SRTF", srtf(procs));
    printResult("Priority (non-preemptive)", priorityNonPreemptive(procs));
    printResult("Priority (preemptive)", priorityPreemptive(procs));
    printResult("Round Robin (q=2)", roundRobin(procs, 2));

    // اختبار idle: العملية الأولى بتوصل متأخر
    std::vector<Process> gap = { {1, 3, 2, 1}, {2, 8, 1, 1} };
    printResult("FCFS with idle gaps", fcfs(gap));
    printResult("Round Robin with idle gaps", roundRobin(gap, 2));

    // اختبار المدخلات الغلط (لازم كلها ترجع ERROR)
    printResult("Burst = 0",        fcfs({ {1, 0, 0, 1} }));
    printResult("Burst < 0",        sjf({ {1, 0, -3, 1} }));
    printResult("Arrival < 0",      srtf({ {1, -1, 2, 1} }));
    printResult("Empty list",       priorityNonPreemptive({}));
    printResult("Duplicate PID",    priorityPreemptive({ {1, 0, 2, 1}, {1, 1, 2, 1} }));
    printResult("Quantum = 0",      roundRobin(procs, 0));
    printResult("Huge burst",       fcfs({ {1, 0, 2000000000, 1} }));
    return 0;
}
