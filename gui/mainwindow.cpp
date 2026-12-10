#include "mainwindow.h"
#include "ganttwidget.h"

#include <algorithm>
#include <QButtonGroup>
#include <QComboBox>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QProgressBar>
#include <QScrollArea>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTextStream>
#include <QVBoxLayout>

// ترتيب الخوارزميات في الـ ComboBox (نفس الأرقام بتتستخدم في runAlgorithm)
enum Algorithm { FCFS = 0, SJF, SRTF, PRIORITY_NP, PRIORITY_P, ROUND_ROBIN, ALGORITHM_COUNT };

static const char *kStyleSheet = R"(
QWidget { background: #1b2535; color: #e8edf7; font-family: "Segoe UI"; font-size: 13px; }
QLabel { background: transparent; }
QFrame#card { background: #222e42; border: 1px solid #2f3d56; border-radius: 16px; }
QFrame#rail { background: #222e42; border-radius: 24px; }
QLabel#title { font-size: 22px; font-weight: 600; }
QLabel#cardTitle { font-size: 15px; font-weight: 600; }
QLabel#muted { color: #8d9bb5; font-size: 12px; }

QPushButton#railBtn { background: #2c3a52; color: #a9b6cf; border: none; border-radius: 19px;
    min-width: 38px; max-width: 38px; min-height: 38px; max-height: 38px; font-size: 17px; }
QPushButton#railBtn:hover { background: #364766; }
QPushButton#railBtn:checked { background: #2d9cff; color: white; }
QPushButton#railBtn::menu-indicator { image: none; }

QPushButton#primary { background: #2d9cff; color: white; border: none; border-radius: 18px;
    min-height: 36px; padding: 0 20px; font-weight: 600; }
QPushButton#primary:hover { background: #4aabff; }
QPushButton#ghost { background: #2c3a52; color: #e8edf7; border: none; border-radius: 18px;
    min-height: 36px; padding: 0 20px; }
QPushButton#ghost:hover { background: #364766; }
QPushButton#roundAdd { background: #2d9cff; color: white; border: none; border-radius: 16px;
    min-width: 32px; max-width: 32px; min-height: 32px; max-height: 32px; font-size: 18px; }
QPushButton#roundAdd:hover { background: #4aabff; }

QComboBox { background: #2c3a52; border: none; border-radius: 17px; padding: 8px 18px; min-width: 190px; }
QComboBox::drop-down { border: none; width: 26px; }
QComboBox QAbstractItemView { background: #222e42; border: 1px solid #2f3d56; outline: none;
    selection-background-color: #2d9cff; }
QSpinBox { background: #2c3a52; border: none; border-radius: 17px; padding: 8px 14px; min-width: 40px; }

QTableWidget { background: transparent; border: none; gridline-color: transparent; outline: none; }
QTableWidget::item { padding: 6px; border-bottom: 1px solid #2c3a52; }
QTableWidget::item:selected { background: rgba(45, 156, 255, 70); color: white; }
QHeaderView { background: transparent; }
QWidget#cellHolder { background: transparent; }
QHeaderView::section { background: transparent; color: #8d9bb5; border: none; padding: 6px; font-weight: normal; }
QTableWidget QLineEdit { background: #2c3a52; border-radius: 6px; padding: 2px 6px; }

QProgressBar { background: #2c3a52; border: none; border-radius: 4px; max-height: 8px; }
QProgressBar::chunk { background: #2d9cff; border-radius: 4px; }

QScrollArea { background: transparent; border: none; }
QScrollArea > QWidget > QWidget { background: transparent; }
QScrollBar:horizontal { background: transparent; height: 10px; }
QScrollBar::handle:horizontal { background: #3a4a66; border-radius: 5px; min-width: 24px; }
QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal { width: 0; }
QScrollBar:vertical { background: transparent; width: 10px; }
QScrollBar::handle:vertical { background: #3a4a66; border-radius: 5px; min-height: 24px; }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }

QMenu { background: #222e42; border: 1px solid #2f3d56; padding: 6px; }
QMenu::item { padding: 8px 22px; border-radius: 6px; }
QMenu::item:selected { background: #2d9cff; }
QToolTip { background: #222e42; color: #e8edf7; border: 1px solid #2f3d56; }
)";

// =====================================================================
//                          بناء الشاشة
// =====================================================================

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle("CPU Scheduler Simulator");
    resize(1280, 800);

    QWidget *central = new QWidget;
    setCentralWidget(central);

    QHBoxLayout *root = new QHBoxLayout(central);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(16);

    root->addWidget(buildRail());

    m_pages = new QStackedWidget;
    m_pages->addWidget(buildSimulatorPage());   // صفحة 0
    m_pages->addWidget(buildComparePage());     // صفحة 1
    root->addWidget(m_pages, 1);

    setStyleSheet(kStyleSheet);

    // عمليات مبدئية عشان الشاشة متبقاش فاضية
    addProcessRow(0, 5, 2);
    addProcessRow(1, 3, 1);
    addProcessRow(2, 1, 3);
    addProcessRow(3, 2, 2);

    onAlgorithmChanged();
}

QFrame *MainWindow::makeCard()
{
    QFrame *card = new QFrame;
    card->setObjectName("card");
    return card;
}

QPushButton *MainWindow::makeRailButton(const QString &glyph, const QString &tooltip, bool checkable)
{
    QPushButton *button = new QPushButton(glyph);
    button->setObjectName("railBtn");
    button->setToolTip(tooltip);
    button->setCheckable(checkable);
    button->setCursor(Qt::PointingHandCursor);
    return button;
}

// الشريط اللي على الشمال (أزرار التنقل)
QWidget *MainWindow::buildRail()
{
    QFrame *rail = new QFrame;
    rail->setObjectName("rail");
    rail->setFixedWidth(60);

    QVBoxLayout *layout = new QVBoxLayout(rail);
    layout->setContentsMargins(11, 14, 11, 14);
    layout->setSpacing(12);

    m_btnSimulator = makeRailButton(QString::fromUtf8("▦"), "Simulator", true);
    m_btnCompare = makeRailButton(QString::fromUtf8("⇄"), "Compare algorithms", true);
    m_btnExport = makeRailButton(QString::fromUtf8("↓"), "Export", false);
    m_btnSimulator->setChecked(true);

    connect(m_btnSimulator, &QPushButton::clicked, this, [this]() { showPage(0); });
    connect(m_btnCompare, &QPushButton::clicked, this, [this]() { showPage(1); });

    // زرار التصدير بيفتح قايمة صغيرة
    QMenu *exportMenu = new QMenu(this);
    exportMenu->addAction("Save Gantt chart as PNG", this, &MainWindow::exportPng);
    exportMenu->addAction("Save results as CSV", this, &MainWindow::exportCsv);
    m_btnExport->setMenu(exportMenu);

    layout->addWidget(m_btnSimulator);
    layout->addWidget(m_btnCompare);
    layout->addWidget(m_btnExport);
    layout->addStretch();
    return rail;
}

// كارت فيه رقم كبير (زي Average waiting)
QFrame *MainWindow::makeMetricCard(const QString &caption, QLabel *&valueLabel, const QString &color)
{
    QFrame *card = makeCard();
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(18, 14, 18, 14);
    layout->setSpacing(2);

    QLabel *captionLabel = new QLabel(caption);
    captionLabel->setObjectName("muted");

    valueLabel = new QLabel("-");
    valueLabel->setStyleSheet("font-size: 28px; font-weight: 600; color: " + color + ";");

    layout->addWidget(captionLabel);
    layout->addWidget(valueLabel);
    return card;
}

// الصفحة الرئيسية: الإدخال + الـ Gantt + النتايج
QWidget *MainWindow::buildSimulatorPage()
{
    QWidget *page = new QWidget;
    QHBoxLayout *pageLayout = new QHBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(16);

    // ================= العمود الأوسط =================
    QVBoxLayout *center = new QVBoxLayout;
    center->setSpacing(14);

    // --- الهيدر: العنوان + اختيار الخوارزمية ---
    QHBoxLayout *header = new QHBoxLayout;
    QVBoxLayout *titles = new QVBoxLayout;
    titles->setSpacing(2);
    QLabel *title = new QLabel("CPU scheduler");
    title->setObjectName("title");
    QLabel *subtitle = new QLabel("Pick an algorithm, edit the processes, then run the simulation");
    subtitle->setObjectName("muted");
    titles->addWidget(title);
    titles->addWidget(subtitle);

    m_algoCombo = new QComboBox;
    m_algoCombo->addItems({"FCFS", "SJF (non-preemptive)", "SRTF (preemptive SJF)",
                           "Priority (non-preemptive)", "Priority (preemptive)", "Round Robin"});
    connect(m_algoCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onAlgorithmChanged);

    m_quantumLabel = new QLabel("Quantum");
    m_quantumLabel->setObjectName("muted");
    m_quantumSpin = new QSpinBox;
    m_quantumSpin->setRange(1, 100);
    m_quantumSpin->setValue(2);
    m_quantumSpin->setButtonSymbols(QAbstractSpinBox::NoButtons);

    header->addLayout(titles);
    header->addStretch();
    header->addWidget(m_quantumLabel);
    header->addWidget(m_quantumSpin);
    header->addSpacing(6);
    header->addWidget(m_algoCombo);
    center->addLayout(header);

    // --- ثلاث كروت للأرقام ---
    QHBoxLayout *metrics = new QHBoxLayout;
    metrics->setSpacing(14);
    metrics->addWidget(makeMetricCard("Average waiting time", m_avgWaitingLabel, "#2d9cff"));
    metrics->addWidget(makeMetricCard("Average turnaround time", m_avgTurnaroundLabel, "#3ddc97"));
    metrics->addWidget(makeMetricCard("Total time", m_totalTimeLabel, "#e8edf7"));
    center->addLayout(metrics);

    // --- كارت الـ Gantt ---
    QFrame *ganttCard = makeCard();
    QVBoxLayout *ganttLayout = new QVBoxLayout(ganttCard);
    ganttLayout->setContentsMargins(18, 14, 18, 14);
    QLabel *ganttTitle = new QLabel("Gantt chart");
    ganttTitle->setObjectName("cardTitle");
    m_gantt = new GanttWidget;
    ganttLayout->addWidget(ganttTitle);
    // الـ Gantt جوه ScrollArea: لو العمليات كتير بيظهر scrollbar أفقي
    QScrollArea *ganttScroll = new QScrollArea;
    ganttScroll->setWidgetResizable(true);
    ganttScroll->setFrameShape(QFrame::NoFrame);
    ganttScroll->setMinimumHeight(150);
    ganttScroll->setWidget(m_gantt);
    ganttLayout->addWidget(ganttScroll);
    center->addWidget(ganttCard);

    // --- كارت جدول النتايج ---
    QFrame *resultsCard = makeCard();
    QVBoxLayout *resultsLayout = new QVBoxLayout(resultsCard);
    resultsLayout->setContentsMargins(18, 14, 18, 14);
    QLabel *resultsTitle = new QLabel("Results");
    resultsTitle->setObjectName("cardTitle");

    m_resultsTable = new QTableWidget(0, 6);
    m_resultsTable->setHorizontalHeaderLabels({"Process", "Arrival", "Burst", "Completion", "Turnaround", "Waiting"});
    m_resultsTable->verticalHeader()->hide();
    m_resultsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resultsTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_resultsTable->setFocusPolicy(Qt::NoFocus);

    resultsLayout->addWidget(resultsTitle);
    resultsLayout->addWidget(m_resultsTable);
    center->addWidget(resultsCard, 1);

    pageLayout->addLayout(center, 1);

    // ================= العمود اليمين: جدول العمليات =================
    QFrame *processCard = makeCard();
    processCard->setFixedWidth(340);
    QVBoxLayout *processLayout = new QVBoxLayout(processCard);
    processLayout->setContentsMargins(18, 14, 18, 16);
    processLayout->setSpacing(10);

    QHBoxLayout *processHeader = new QHBoxLayout;
    QLabel *processTitle = new QLabel("Processes");
    processTitle->setObjectName("cardTitle");
    QPushButton *addButton = new QPushButton("+");
    addButton->setObjectName("roundAdd");
    addButton->setToolTip("Add process");
    addButton->setCursor(Qt::PointingHandCursor);
    connect(addButton, &QPushButton::clicked, this, &MainWindow::addProcess);
    processHeader->addWidget(processTitle);
    processHeader->addStretch();
    processHeader->addWidget(addButton);
    processLayout->addLayout(processHeader);

    QLabel *hint = new QLabel("Double-click a cell to edit it");
    hint->setObjectName("muted");
    processLayout->addWidget(hint);

    m_processTable = new QTableWidget(0, 4);
    m_processTable->setHorizontalHeaderLabels({"Process", "Arrival", "Burst", "Priority"});
    m_processTable->verticalHeader()->hide();
    m_processTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_processTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_processTable->setSelectionMode(QAbstractItemView::SingleSelection);
    processLayout->addWidget(m_processTable, 1);

    QHBoxLayout *editButtons = new QHBoxLayout;
    QPushButton *deleteButton = new QPushButton("Delete");
    QPushButton *clearButton = new QPushButton("Clear all");
    deleteButton->setObjectName("ghost");
    clearButton->setObjectName("ghost");
    connect(deleteButton, &QPushButton::clicked, this, &MainWindow::deleteProcess);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::clearProcesses);
    editButtons->addWidget(deleteButton);
    editButtons->addWidget(clearButton);
    processLayout->addLayout(editButtons);

    QHBoxLayout *runButtons = new QHBoxLayout;
    QPushButton *runButton = new QPushButton("Run");
    QPushButton *animateButton = new QPushButton("Animate");
    runButton->setObjectName("primary");
    animateButton->setObjectName("ghost");
    connect(runButton, &QPushButton::clicked, this, &MainWindow::onRun);
    connect(animateButton, &QPushButton::clicked, this, &MainWindow::onAnimate);
    runButtons->addWidget(runButton);
    runButtons->addWidget(animateButton);
    processLayout->addLayout(runButtons);

    pageLayout->addWidget(processCard);
    return page;
}

// صفحة المقارنة بين كل الخوارزميات
QWidget *MainWindow::buildComparePage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);

    QLabel *title = new QLabel("Compare algorithms");
    title->setObjectName("title");
    QLabel *subtitle = new QLabel("Same processes, every algorithm. Lower is better (the best value is marked with a star).");
    subtitle->setObjectName("muted");
    layout->addWidget(title);
    layout->addWidget(subtitle);

    QFrame *card = makeCard();
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 14, 18, 14);

    m_compareTable = new QTableWidget(ALGORITHM_COUNT, 4);
    m_compareTable->setHorizontalHeaderLabels({"Algorithm", "Avg waiting", "Avg turnaround", "Waiting (bar)"});
    m_compareTable->verticalHeader()->hide();
    m_compareTable->verticalHeader()->setDefaultSectionSize(52);
    m_compareTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_compareTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_compareTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_compareTable->setFocusPolicy(Qt::NoFocus);
    cardLayout->addWidget(m_compareTable);

    layout->addWidget(card, 1);
    return page;
}

// =====================================================================
//                          جدول العمليات
// =====================================================================

// بتحط خلية رقم في الجدول (في النص وقابلة للتعديل)
static QTableWidgetItem *makeNumberItem(int value)
{
    QTableWidgetItem *item = new QTableWidgetItem(QString::number(value));
    item->setTextAlignment(Qt::AlignCenter);
    return item;
}

void MainWindow::addProcessRow(int arrival, int burst, int priority)
{
    int row = m_processTable->rowCount();
    m_processTable->insertRow(row);

    // الخلية الأولى: اسم العملية (مش قابلة للتعديل)
    QTableWidgetItem *name = new QTableWidgetItem;
    name->setFlags(name->flags() & ~Qt::ItemIsEditable);
    name->setTextAlignment(Qt::AlignCenter);
    m_processTable->setItem(row, 0, name);

    m_processTable->setItem(row, 1, makeNumberItem(arrival));
    m_processTable->setItem(row, 2, makeNumberItem(burst));
    m_processTable->setItem(row, 3, makeNumberItem(priority));
    renumberProcesses();
}

// بتظبط الأسماء P1, P2, P3 ... والألوان بعد أي إضافة أو حذف
void MainWindow::renumberProcesses()
{
    for (int row = 0; row < m_processTable->rowCount(); row++) {
        QTableWidgetItem *name = m_processTable->item(row, 0);
        name->setText("P" + QString::number(row + 1));
        name->setForeground(GanttWidget::processColor(row + 1));
        QFont font = name->font();
        font.setBold(true);
        name->setFont(font);
    }
}

void MainWindow::addProcess()
{
    addProcessRow(0, 1, 1);
    m_processTable->scrollToBottom();
}

void MainWindow::deleteProcess()
{
    int row = m_processTable->currentRow();
    if (row < 0) {
        QMessageBox::information(this, "Delete", "Select a process first.");
        return;
    }
    m_processTable->removeRow(row);
    renumberProcesses();
}

void MainWindow::clearProcesses()
{
    m_processTable->setRowCount(0);
}

// بتقرا الجدول وتحوله لـ vector<Process>. بترجع false لو في خطأ في الإدخال
bool MainWindow::readProcesses(std::vector<Process> &out)
{
    out.clear();
    int rows = m_processTable->rowCount();
    if (rows == 0) {
        QMessageBox::warning(this, "No processes", "Add at least one process first.");
        return false;
    }

    for (int row = 0; row < rows; row++) {
        bool okArrival = false, okBurst = false, okPriority = false;
        int arrival = m_processTable->item(row, 1)->text().trimmed().toInt(&okArrival);
        int burst = m_processTable->item(row, 2)->text().trimmed().toInt(&okBurst);
        int priority = m_processTable->item(row, 3)->text().trimmed().toInt(&okPriority);

        if (!okArrival || !okBurst || !okPriority || arrival < 0 || burst <= 0) {
            QMessageBox::warning(this, "Invalid input",
                QString("Please check P%1:\n- Arrival must be a number (0 or more)\n"
                        "- Burst must be a number greater than 0\n- Priority must be a whole number")
                    .arg(row + 1));
            return false;
        }
        out.push_back(Process(row + 1, arrival, burst, priority));
    }
    return true;
}

// =====================================================================
//                         تشغيل الخوارزميات
// =====================================================================

void MainWindow::onAlgorithmChanged()
{
    int index = m_algoCombo->currentIndex();
    bool usesPriority = (index == PRIORITY_NP || index == PRIORITY_P);
    bool usesQuantum = (index == ROUND_ROBIN);

    m_processTable->setColumnHidden(3, !usesPriority);   // عمود Priority
    m_quantumLabel->setVisible(usesQuantum);              // خانة Quantum
    m_quantumSpin->setVisible(usesQuantum);
}

Result MainWindow::runAlgorithm(int algorithmIndex, const std::vector<Process> &procs)
{
    switch (algorithmIndex) {
    case FCFS:        return fcfs(procs);
    case SJF:         return sjf(procs);
    case SRTF:        return srtf(procs);
    case PRIORITY_NP: return priorityNonPreemptive(procs);
    case PRIORITY_P:  return priorityPreemptive(procs);
    default:          return roundRobin(procs, m_quantumSpin->value());
    }
}

void MainWindow::onRun()     { runSimulation(false); }
void MainWindow::onAnimate() { runSimulation(true); }

void MainWindow::runSimulation(bool animate)
{
    std::vector<Process> procs;
    if (!readProcesses(procs)) return;

    Result result = runAlgorithm(m_algoCombo->currentIndex(), procs);
    if (!result.error.empty()) {   // الـ core رفض المدخلات
        QMessageBox::warning(this, "Invalid input", QString::fromStdString(result.error));
        return;
    }
    m_lastResult = result;
    m_hasResult = true;
    showResult(result, animate);
}

void MainWindow::showResult(const Result &result, bool animate)
{
    // الأرقام الكبيرة
    m_avgWaitingLabel->setText(QString::number(result.avgWaiting, 'f', 2));
    m_avgTurnaroundLabel->setText(QString::number(result.avgTurnaround, 'f', 2));
    int total = result.gantt.empty() ? 0 : result.gantt.back().end;
    m_totalTimeLabel->setText(QString::number(total));

    // الـ Gantt
    m_gantt->setSlices(result.gantt, animate);

    // جدول النتايج
    m_resultsTable->setRowCount((int)result.processes.size());
    for (int row = 0; row < (int)result.processes.size(); row++) {
        const Process &p = result.processes[row];
        int values[6] = {p.pid, p.arrival, p.burst, p.completion, p.turnaround, p.waiting};

        for (int col = 0; col < 6; col++) {
            QString text = (col == 0) ? "P" + QString::number(values[0]) : QString::number(values[col]);
            QTableWidgetItem *item = new QTableWidgetItem(text);
            item->setTextAlignment(Qt::AlignCenter);
            if (col == 0) {
                item->setForeground(GanttWidget::processColor(p.pid));
                QFont font = item->font();
                font.setBold(true);
                item->setFont(font);
            }
            m_resultsTable->setItem(row, col, item);
        }
    }
}

// =====================================================================
//                      صفحة المقارنة + التصدير
// =====================================================================

void MainWindow::showPage(int index)
{
    m_pages->setCurrentIndex(index);
    m_btnSimulator->setChecked(index == 0);
    m_btnCompare->setChecked(index == 1);
    if (index == 1) refreshComparison();
}

void MainWindow::refreshComparison()
{
    std::vector<Process> procs;
    if (!readProcesses(procs)) return;

    QString names[ALGORITHM_COUNT] = {"FCFS", "SJF", "SRTF", "Priority (non-preemptive)", "Priority (preemptive)",
                                      "Round Robin (q=" + QString::number(m_quantumSpin->value()) + ")"};

    // شغّل كل الخوارزميات ودوّر على أحسن قيمة وأكبر قيمة
    Result results[ALGORITHM_COUNT];
    double bestWaiting = 1e18, bestTurnaround = 1e18, maxWaiting = 0;
    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        results[i] = runAlgorithm(i, procs);
        if (!results[i].error.empty()) {
            QMessageBox::warning(this, "Invalid input", QString::fromStdString(results[i].error));
            return;
        }
        bestWaiting = std::min(bestWaiting, results[i].avgWaiting);
        bestTurnaround = std::min(bestTurnaround, results[i].avgTurnaround);
        maxWaiting = std::max(maxWaiting, results[i].avgWaiting);
    }

    for (int i = 0; i < ALGORITHM_COUNT; i++) {
        bool bestW = results[i].avgWaiting <= bestWaiting + 1e-9;
        bool bestT = results[i].avgTurnaround <= bestTurnaround + 1e-9;

        QTableWidgetItem *nameItem = new QTableWidgetItem(names[i]);
        QTableWidgetItem *waitingItem = new QTableWidgetItem(
            QString::number(results[i].avgWaiting, 'f', 2) + (bestW ? "  ★" : ""));
        QTableWidgetItem *turnaroundItem = new QTableWidgetItem(
            QString::number(results[i].avgTurnaround, 'f', 2) + (bestT ? "  ★" : ""));
        waitingItem->setTextAlignment(Qt::AlignCenter);
        turnaroundItem->setTextAlignment(Qt::AlignCenter);
        if (bestW) waitingItem->setForeground(QColor("#3ddc97"));
        if (bestT) turnaroundItem->setForeground(QColor("#3ddc97"));

        m_compareTable->setItem(i, 0, nameItem);
        m_compareTable->setItem(i, 1, waitingItem);
        m_compareTable->setItem(i, 2, turnaroundItem);

        // شريط يوضح الـ waiting بالنسبة لأكبر قيمة
        QProgressBar *bar = new QProgressBar;
        bar->setRange(0, 100);
        bar->setValue(maxWaiting > 0 ? int(results[i].avgWaiting / maxWaiting * 100) : 0);
        bar->setTextVisible(false);
        QWidget *holder = new QWidget;           // عشان الشريط يتوسّط في الخلية
        holder->setObjectName("cellHolder");
        QVBoxLayout *holderLayout = new QVBoxLayout(holder);
        holderLayout->setContentsMargins(8, 0, 8, 0);
        holderLayout->addWidget(bar);
        m_compareTable->setCellWidget(i, 3, holder);
    }
}

void MainWindow::exportPng()
{
    if (!m_hasResult) {
        QMessageBox::information(this, "Export", "Run a simulation first.");
        return;
    }
    QString path = QFileDialog::getSaveFileName(this, "Save Gantt chart", "gantt.png", "PNG image (*.png)");
    if (path.isEmpty()) return;

    QPixmap pixmap(m_gantt->size());
    pixmap.fill(QColor("#222e42"));
    m_gantt->render(&pixmap);
    if (!pixmap.save(path)) QMessageBox::warning(this, "Export", "Could not save the image.");
}

void MainWindow::exportCsv()
{
    if (!m_hasResult) {
        QMessageBox::information(this, "Export", "Run a simulation first.");
        return;
    }
    QString path = QFileDialog::getSaveFileName(this, "Save results", "results.csv", "CSV file (*.csv)");
    if (path.isEmpty()) return;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Export", "Could not open the file for writing.");
        return;
    }

    QTextStream out(&file);
    out << "Process,Arrival,Burst,Priority,Completion,Turnaround,Waiting\n";
    for (const Process &p : m_lastResult.processes) {
        out << "P" << p.pid << "," << p.arrival << "," << p.burst << "," << p.priority << ","
            << p.completion << "," << p.turnaround << "," << p.waiting << "\n";
    }
    out << "Average,,,,," << QString::number(m_lastResult.avgTurnaround, 'f', 2) << ","
        << QString::number(m_lastResult.avgWaiting, 'f', 2) << "\n";
}
