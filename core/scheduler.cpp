#include "scheduler.h"
#include <algorithm>
#include <climits>
#include <queue>
#include <string>

static const int MAX_VALUE = 1000000;

std::string validateProcesses(const std::vector<Process>& procs) {
    if (procs.empty()) return "No processes were given.";

    for (size_t i = 0; i < procs.size(); i++) {
        const Process& p = procs[i];
        std::string name = "P" + std::to_string(p.pid);

        if (p.burst <= 0)         return name + ": burst time must be greater than 0.";
        if (p.arrival < 0)        return name + ": arrival time cannot be negative.";
        if (p.burst > MAX_VALUE || p.arrival > MAX_VALUE)
            return name + ": values larger than " + std::to_string(MAX_VALUE) + " are not supported.";

        // نفس الـ PID مرتين؟
        for (size_t j = i + 1; j < procs.size(); j++) {
            if (procs[j].pid == p.pid) return "Two processes have the same PID (" + name + ").";
        }
    }
    return "";
}

namespace {

enum Mode {
    BY_ARRIVAL,    
    BY_BURST,     
    BY_PRIORITY    
};

void addSlice(std::vector<GanttSlice>& gantt, int pid, int start, int end) {
    if (!gantt.empty() && gantt.back().pid == pid && gantt.back().end == start) {
        gantt.back().end = end;
    } else {
        gantt.push_back({pid, start, end});
    }
}

int keyOf(const Process& p, int remaining, Mode mode) {
    if (mode == BY_ARRIVAL) return p.arrival;
    if (mode == BY_BURST)   return remaining;
    return p.priority;
}

bool isBetter(const Process& a, int remA, const Process& b, int remB, Mode mode) {
    int keyA = keyOf(a, remA, mode);
    int keyB = keyOf(b, remB, mode);
    if (keyA != keyB) return keyA < keyB;
    if (a.arrival != b.arrival) return a.arrival < b.arrival;
    return a.pid < b.pid;
}

void finish(Result& result) {
    double sumWaiting = 0, sumTurnaround = 0;
    for (Process& p : result.processes) {
        p.turnaround = p.completion - p.arrival;
        p.waiting = p.turnaround - p.burst;
        sumWaiting += p.waiting;
        sumTurnaround += p.turnaround;
    }
    int n = (int)result.processes.size();
    if (n > 0) {
        result.avgWaiting = sumWaiting / n;
        result.avgTurnaround = sumTurnaround / n;
    }
}

Result runNonPreemptive(std::vector<Process> procs, Mode mode) {
    Result result;
    result.error = validateProcesses(procs);
    if (!result.error.empty()) return result;  
    result.processes = procs;
    int n = (int)procs.size();

    std::vector<int> remaining(n);
    for (int i = 0; i < n; i++) remaining[i] = procs[i].burst;

    std::vector<bool> finished(n, false);
    int time = 0;
    int done = 0;

    while (done < n) {
        
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (finished[i] || procs[i].arrival > time) continue;
            if (best == -1 || isBetter(procs[i], remaining[i], procs[best], remaining[best], mode)) {
                best = i;
            }
        }

       
        if (best == -1) {
            int nextArrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (!finished[i]) nextArrival = std::min(nextArrival, procs[i].arrival);
            }
            addSlice(result.gantt, -1, time, nextArrival);
            time = nextArrival;
            continue;
        }

        int start = time;
        time += procs[best].burst;
        addSlice(result.gantt, procs[best].pid, start, time);

        result.processes[best].completion = time;
        finished[best] = true;
        done++;
    }

    finish(result);
    return result;
}

Result runPreemptive(std::vector<Process> procs, Mode mode) {
    Result result;
    result.error = validateProcesses(procs);
    if (!result.error.empty()) return result;
    result.processes = procs;
    int n = (int)procs.size();

    std::vector<int> remaining(n);
    for (int i = 0; i < n; i++) remaining[i] = procs[i].burst;

    int time = 0;
    int done = 0;

    while (done < n) {
        int best = -1;
        for (int i = 0; i < n; i++) {
            if (remaining[i] == 0 || procs[i].arrival > time) continue;
            if (best == -1 || isBetter(procs[i], remaining[i], procs[best], remaining[best], mode)) {
                best = i;
            }
        }

        if (best == -1) {
            int nextArrival = INT_MAX;
            for (int i = 0; i < n; i++) {
                if (remaining[i] > 0) nextArrival = std::min(nextArrival, procs[i].arrival);
            }
            addSlice(result.gantt, -1, time, nextArrival);
            time = nextArrival;
            continue;
        }

        addSlice(result.gantt, procs[best].pid, time, time + 1);
        remaining[best]--;
        time++;

        if (remaining[best] == 0) {
            result.processes[best].completion = time;
            done++;
        }
    }

    finish(result);
    return result;
}

} 


Result fcfs(std::vector<Process> procs)                  { return runNonPreemptive(procs, BY_ARRIVAL); }
Result sjf(std::vector<Process> procs)                   { return runNonPreemptive(procs, BY_BURST); }
Result priorityNonPreemptive(std::vector<Process> procs) { return runNonPreemptive(procs, BY_PRIORITY); }
Result srtf(std::vector<Process> procs)                  { return runPreemptive(procs, BY_BURST); }
Result priorityPreemptive(std::vector<Process> procs)    { return runPreemptive(procs, BY_PRIORITY); }


Result roundRobin(std::vector<Process> procs, int quantum) {
    Result result;
    result.error = validateProcesses(procs);
    if (result.error.empty() && quantum < 1) result.error = "Quantum must be at least 1.";
    if (!result.error.empty()) return result;
    result.processes = procs;
    int n = (int)procs.size();

    std::vector<int> order(n);
    for (int i = 0; i < n; i++) order[i] = i;
    std::sort(order.begin(), order.end(), [&](int a, int b) {
        if (procs[a].arrival != procs[b].arrival) return procs[a].arrival < procs[b].arrival;
        return procs[a].pid < procs[b].pid;
    });

    std::vector<int> remaining(n);
    for (int i = 0; i < n; i++) remaining[i] = procs[i].burst;

    std::queue<int> ready;   
    int next = 0;           
    int time = 0;
    int done = 0;

    while (done < n) {
        while (next < n && procs[order[next]].arrival <= time) {
            ready.push(order[next]);
            next++;
        }

        if (ready.empty()) {
            int arrivalTime = procs[order[next]].arrival;
            addSlice(result.gantt, -1, time, arrivalTime);
            time = arrivalTime;
            continue;
        }

        int current = ready.front();
        ready.pop();

       
        int runTime = std::min(quantum, remaining[current]);
        addSlice(result.gantt, procs[current].pid, time, time + runTime);
        time += runTime;
        remaining[current] -= runTime;

        while (next < n && procs[order[next]].arrival <= time) {
            ready.push(order[next]);
            next++;
        }

        if (remaining[current] > 0) {
            ready.push(current);                 
        } else {
            result.processes[current].completion = time;
            done++;
        }
    }

    finish(result);
    return result;
}
