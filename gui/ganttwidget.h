#pragma once
#include <QWidget>
#include <QTimer>
#include <QColor>
#include <vector>
#include "process.h"

class GanttWidget : public QWidget
{
    Q_OBJECT
public:
    explicit GanttWidget(QWidget *parent = nullptr);

    void setSlices(const std::vector<GanttSlice> &slices, bool animate);

    static QColor processColor(int pid);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;   

private slots:
    void animationStep();

private:
    double unitWidth() const; 
    std::vector<GanttSlice> m_slices;
    double m_visibleTime = 0;  
    int m_totalTime = 0;      
    QTimer m_timer;
};
