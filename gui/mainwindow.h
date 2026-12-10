#pragma once
#include <QMainWindow>
#include <vector>
#include "scheduler.h"

class QComboBox;
class QSpinBox;
class QTableWidget;
class QLabel;
class QPushButton;
class QStackedWidget;
class QFrame;
class GanttWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onAlgorithmChanged();   // يظهر/يخفي عمود الـ Priority وخانة الـ Quantum
    void addProcess();
    void deleteProcess();
    void clearProcesses();
    void onRun();                // رسم فوري
    void onAnimate();            // رسم خطوة بخطوة
    void showPage(int index);    // 0 = Simulator ، 1 = Compare
    void exportPng();
    void exportCsv();

private:
    // ---- بناء الشاشة ----
    QWidget *buildRail();
    QWidget *buildSimulatorPage();
    QWidget *buildComparePage();
    QFrame *makeCard();
    QFrame *makeMetricCard(const QString &caption, QLabel *&valueLabel, const QString &color);
    QPushButton *makeRailButton(const QString &glyph, const QString &tooltip, bool checkable);

    // ---- منطق البرنامج ----
    void addProcessRow(int arrival, int burst, int priority);
    void renumberProcesses();
    bool readProcesses(std::vector<Process> &out);
    Result runAlgorithm(int algorithmIndex, const std::vector<Process> &procs);
    void runSimulation(bool animate);
    void showResult(const Result &result, bool animate);
    void refreshComparison();

    // ---- عناصر الشاشة ----
    QStackedWidget *m_pages;
    QPushButton *m_btnSimulator;
    QPushButton *m_btnCompare;
    QPushButton *m_btnExport;

    QComboBox *m_algoCombo;
    QLabel *m_quantumLabel;
    QSpinBox *m_quantumSpin;

    QLabel *m_avgWaitingLabel;
    QLabel *m_avgTurnaroundLabel;
    QLabel *m_totalTimeLabel;

    GanttWidget *m_gantt;
    QTableWidget *m_resultsTable;
    QTableWidget *m_processTable;
    QTableWidget *m_compareTable;

    // آخر نتيجة (عشان التصدير)
    Result m_lastResult;
    bool m_hasResult = false;
};
