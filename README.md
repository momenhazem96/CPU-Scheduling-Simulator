# OS Scheduler Simulator (C++ / Qt 6)

FCFS, SJF, SRTF, Priority (preemptive / non-preemptive), Round Robin.

## الملفات
- core/    الخوارزميات (C++ عادي من غير Qt): process.h, scheduler.h, scheduler.cpp
- gui/     الواجهة (Qt Widgets): main.cpp, mainwindow.*, ganttwidget.*
- core/test_console.cpp  اختبار الخوارزميات في الـ console

## التشغيل من VS Code
1. افتح فولدر OSScheduler في VS Code.
2. لو إصدار Qt عندك مش 6.12.1، عدّل المسار في .vscode/settings.json (CMAKE_PREFIX_PATH).
3. Ctrl+Shift+P  ->  CMake: Select a Kit  ->  اختار MinGW (Qt/Tools/mingw1510_64).
4. Ctrl+Shift+P  ->  CMake: Configure  ثم  CMake: Build.
5. شغّل OSScheduler.exe من فولدر build (لازم مسارات Qt و MinGW تكون في الـ PATH).



## من الـ Terminal
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/mingw_64
cmake --build build
./build/core_test.exe      (اختبار الخوارزميات)
./build/OSScheduler.exe    (البرنامج)
