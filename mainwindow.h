#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "sortcanvas.h"
#include "sortworker.h"

#include <QMainWindow>
#include <QThread>
#include <vector>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void startVisualize(int algorithmIdx, int delayMs, std::vector<int> values);

private slots:
    void onSortClicked();
    void onPauseClicked();
    void onStopClicked();
    void onShuffleClicked();
    void onColumnCountChanged(int count);
    void onDelayChanged(int delayMs);
    void onAlgorithmChanged(int index);

    void onStatsUpdated(int comparisons, int swaps);
    void onSortFinished(bool completed);

private:
    Ui::MainWindow *ui;
    SortCanvas *m_canvas = nullptr;
    SortWorker *m_worker = nullptr;
    QThread m_workerThread;

    int m_columnCount = 45;
    int m_delayMs = 25;
    bool m_isRunning = false;

    void applyTheme();
    void setupLegend();
    void generateData();
    void setRunningState(bool running);
    void updateAlgorithmInfo(int index);
};

#endif // MAINWINDOW_H
