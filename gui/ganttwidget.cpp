#include "ganttwidget.h"
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>
#include <algorithm>

static const int kMargin = 10;
static const int kMinUnitWidth = 26;   // أقل عرض لوحدة الزمن: لو العمليات كتير الرسم بيتمدد وبيظهر scrollbar

GanttWidget::GanttWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumHeight(110);
    setMouseTracking(true);
    connect(&m_timer, &QTimer::timeout, this, &GanttWidget::animationStep);
}

QColor GanttWidget::processColor(int pid)
{
    static const char *colors[] = {"#2d9cff", "#ff6b4a", "#d4e84a", "#a78bfa",
                                   "#3ddc97", "#ffb84a", "#ff7eb6", "#5ad1e6"};
    if (pid >= 1 && pid <= 8) return QColor(colors[pid - 1]);
    // أكتر من 8 عمليات: نولّد لون مختلف لكل واحدة
    return QColor::fromHsv((pid * 57) % 360, 170, 235);
}

void GanttWidget::setSlices(const std::vector<GanttSlice> &slices, bool animate)
{
    m_slices = slices;
    m_totalTime = m_slices.empty() ? 0 : m_slices.back().end;
    m_timer.stop();

    // لو الـ Gantt طويل: وسّع الويدجت بدل ما نضغط البلوكات (الـ ScrollArea بيعمل scroll)
    setMinimumWidth(2 * kMargin + m_totalTime * kMinUnitWidth);

    if (animate && m_totalTime > 0) {
        m_visibleTime = 0;
        m_timer.start(30);              // كل 30 ملي ثانية خطوة
    } else {
        m_visibleTime = m_totalTime;    // ارسم كله مرة واحدة
    }
    update();
}

double GanttWidget::unitWidth() const
{
    return (width() - 2 * kMargin) / double(m_totalTime);
}

void GanttWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (m_slices.empty()) return;
    double time = (event->position().x() - kMargin) / unitWidth();

    for (const GanttSlice &s : m_slices) {
        if (time >= s.start && time < s.end && s.start < m_visibleTime) {
            QString who = (s.pid < 0) ? QString("Idle") : "P" + QString::number(s.pid);
            QToolTip::showText(event->globalPosition().toPoint(),
                               QString("%1: %2 → %3  (%4 units)").arg(who).arg(s.start).arg(s.end).arg(s.end - s.start),
                               this);
            return;
        }
    }
    QToolTip::hideText();
}

void GanttWidget::animationStep()
{
    // الـ animation كله ياخد حوالي 4 ثواني مهما كان طول الـ Gantt
    m_visibleTime += m_totalTime / 133.0;
    if (m_visibleTime >= m_totalTime) {
        m_visibleTime = m_totalTime;
        m_timer.stop();
    }
    update();
}

void GanttWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    if (m_slices.empty()) {
        p.setPen(QColor("#8d9bb5"));
        p.drawText(rect(), Qt::AlignCenter, "Run a simulation to see the Gantt chart");
        return;
    }

    const int margin = kMargin;
    const int barY = 18;
    const int barHeight = 46;
    double unit = unitWidth();   // عدد البيكسلات لكل وحدة زمن

    QFont normalFont = font();
    QFont boldFont = font();
    boldFont.setBold(true);

    // ---- ارسم الفترات (البلوكات الملونة) ----
    for (const GanttSlice &s : m_slices) {
        if (m_visibleTime <= s.start) break;
        double visibleEnd = std::min<double>(s.end, m_visibleTime);

        QRectF rect(margin + s.start * unit + 1, barY, (visibleEnd - s.start) * unit - 2, barHeight);
        if (rect.width() < 1) continue;

        QColor color = (s.pid < 0) ? QColor("#34425c") : processColor(s.pid);
        p.setPen(Qt::NoPen);
        p.setBrush(color);
        p.drawRoundedRect(rect, 8, 8);

        if (rect.width() > 22) {
            QString label = (s.pid < 0) ? "idle" : "P" + QString::number(s.pid);
            if (s.pid < 0)                    p.setPen(QColor("#8d9bb5"));
            else if (color.lightness() > 150) p.setPen(QColor("#1b2535"));   // لون غامق على الألوان الفاتحة
            else                              p.setPen(Qt::white);
            p.setFont(boldFont);
            p.drawText(rect, Qt::AlignCenter, label);
        }
    }

    // ---- ارسم الأرقام اللي تحت (الأوقات) ----
    std::vector<int> ticks;
    for (const GanttSlice &s : m_slices) ticks.push_back(s.start);
    ticks.push_back(m_totalTime);

    p.setFont(normalFont);
    p.setPen(QColor("#8d9bb5"));
    double lastX = -1000;
    for (int t : ticks) {
        if (t > m_visibleTime + 1e-9) break;
        double x = margin + t * unit;
        if (x - lastX < 22) continue;    // متحطش رقمين فوق بعض
        p.drawText(QRectF(x - 20, barY + barHeight + 6, 40, 18), Qt::AlignHCenter | Qt::AlignTop,
                   QString::number(t));
        lastX = x;
    }
}
