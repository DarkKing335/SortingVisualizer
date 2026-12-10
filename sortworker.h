#ifndef SORTWORKER_H
#define SORTWORKER_H

#include "sortcanvas.h"

#include <QObject>
#include <atomic>
#include <vector>

class SortWorker : public QObject
{
    Q_OBJECT

public:
    explicit SortWorker(QObject *parent = nullptr);

    void setDelayMs(int delayMs);
    void setPaused(bool paused);
    bool isPaused() const;

public slots:
    void visualize(int algorithmIdx, int delayMs, std::vector<int> values);

signals:
    void swapBars(int i, int j);
    void slideBar(int fromIdx, int toIdx);
    void barStateChanged(int i, BarState state);
    void allStatesChanged(BarState state);
    void statsUpdated(int comparisons, int swaps);
    void finished(bool completed);

private:
    std::atomic<int> m_delayMs{30};
    std::atomic<bool> m_paused{false};
    std::vector<int> m_arr;
    int m_comparisons = 0;
    int m_swaps = 0;

    bool isCancelled() const;
    bool sleepMs(int ms);
    bool stepDelay();

    void compare(int i, int j);
    void swapElements(int i, int j);
    void slideElement(int fromIdx, int toIdx);

    void bubbleSort();
    void selectionSort();
    void insertionSort();
    void merge(int start, int mid, int end);
    void mergeSort(int start, int end);
    void quickSort(int start, int end);
    void heapify(int parent, int n);
    void heapSort();
    void playCompletionSweep();
};

#endif // SORTWORKER_H
