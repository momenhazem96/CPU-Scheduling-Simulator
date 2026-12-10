#pragma once
#include <string>
#include <vector>
#include "process.h"

// بتتأكد إن المدخلات سليمة. بترجع نص فاضي لو كله تمام، أو رسالة الخطأ.
// كل الخوارزميات بتنادي عليها لوحدها، فمفيش حاجة غلط توصل للحساب.
std::string validateProcesses(const std::vector<Process>& procs);

// كل خوارزمية بتاخد قايمة العمليات وبترجع Result (Gantt + المتوسطات)

Result fcfs(std::vector<Process> procs);                  // First Come First Served
Result sjf(std::vector<Process> procs);                   // Shortest Job First (non-preemptive)
Result srtf(std::vector<Process> procs);                  // Shortest Remaining Time First (preemptive)
Result priorityNonPreemptive(std::vector<Process> procs); // Priority بدون مقاطعة
Result priorityPreemptive(std::vector<Process> procs);    // Priority مع مقاطعة
Result roundRobin(std::vector<Process> procs, int quantum);

// لو result.error مش فاضية يبقى في خطأ في المدخلات.
