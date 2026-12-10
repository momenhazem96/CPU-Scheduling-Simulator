#pragma once
#include <string>
#include <vector>

// ===== العملية (Process) =====
struct Process {
    int pid;          // رقم العملية (1, 2, 3 ...)
    int arrival;      // وقت الوصول
    int burst;        // وقت التنفيذ
    int priority;     // الأولوية (الرقم الأقل = أولوية أعلى)

    // دي بتتملي بعد ما الخوارزمية تخلص
    int completion = 0;   // وقت الانتهاء
    int turnaround = 0;   // Turnaround = Completion - Arrival
    int waiting = 0;      // Waiting    = Turnaround - Burst

    Process(int pid = 0, int arrival = 0, int burst = 0, int priority = 0)
        : pid(pid), arrival(arrival), burst(burst), priority(priority) {}
};

// ===== فترة واحدة في الـ Gantt chart =====
// pid = -1 معناها الـ CPU فاضي (idle)
struct GanttSlice {
    int pid;
    int start;
    int end;
};

// ===== نتيجة أي خوارزمية =====
struct Result {
    std::vector<Process> processes;   // العمليات بعد حساب الأوقات
    std::vector<GanttSlice> gantt;    // الـ Gantt chart
    double avgWaiting = 0;            // متوسط وقت الانتظار
    double avgTurnaround = 0;         // متوسط الـ Turnaround
    std::string error;                // لو مش فاضية: المدخلات غلط (والباقي فاضي)
};
