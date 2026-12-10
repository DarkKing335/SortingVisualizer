#include "sortworker.h"

#include <QThread>
#include <algorithm>
#include <cstdlib>

SortWorker::SortWorker(QObject *parent)
    : QObject(parent)
{
}

void SortWorker::setDelayMs(int delayMs)
{
    m_delayMs.store(std::max(1, delayMs), std::memory_order_relaxed);
}

void SortWorker::setPaused(bool paused)
{
    m_paused.store(paused, std::memory_order_relaxed);
}

bool SortWorker::isPaused() const
{
    return m_paused.load(std::memory_order_relaxed);
}

bool SortWorker::isCancelled() const
{
    return QThread::currentThread()->isInterruptionRequested();
}

bool SortWorker::sleepMs(int ms)
{
    int elapsed = 0;
    while (elapsed < ms) {
        if (isCancelled())
            return false;
        while (m_paused.load(std::memory_order_relaxed)) {
            if (isCancelled())
                return false;
            QThread::msleep(15);
        }
        int chunk = std::min(10, ms - elapsed);
        QThread::msleep(static_cast<unsigned long>(chunk));
        elapsed += chunk;
    }
    return !isCancelled();
}

bool SortWorker::stepDelay()
{
    return sleepMs(m_delayMs.load(std::memory_order_relaxed));
}

void SortWorker::visualize(int algorithmIdx, int delayMs, std::vector<int> values)
{
    m_delayMs.store(std::max(1, delayMs), std::memory_order_relaxed);
    m_paused.store(false, std::memory_order_relaxed);
    m_arr = std::move(values);
    m_comparisons = 0;
    m_swaps = 0;

    emit allStatesChanged(BarState::Default);
    emit statsUpdated(0, 0);

    switch (algorithmIdx) {
    case 0:
        bubbleSort();
        break;
    case 1:
        selectionSort();
        break;
    case 2:
        insertionSort();
        break;
    case 3:
        if (!m_arr.empty())
            mergeSort(0, static_cast<int>(m_arr.size()) - 1);
        break;
    case 4:
        if (!m_arr.empty())
            quickSort(0, static_cast<int>(m_arr.size()) - 1);
        break;
    case 5:
        heapSort();
        break;
    default:
        break;
    }

    if (isCancelled()) {
        emit finished(false);
        return;
    }

    playCompletionSweep();
    emit finished(!isCancelled());
}

void SortWorker::compare(int i, int j)
{
    if (i == j || isCancelled())
        return;

    ++m_comparisons;
    emit statsUpdated(m_comparisons, m_swaps);

    emit barStateChanged(i, BarState::Comparing);
    emit barStateChanged(j, BarState::Comparing);

    stepDelay();

    emit barStateChanged(i, BarState::Default);
    emit barStateChanged(j, BarState::Default);
}

void SortWorker::swapElements(int i, int j)
{
    if (i == j || isCancelled())
        return;

    ++m_swaps;
    emit statsUpdated(m_comparisons, m_swaps);

    emit barStateChanged(i, BarState::Swapping);
    emit barStateChanged(j, BarState::Swapping);
    if (!stepDelay())
        return;

    std::swap(m_arr[i], m_arr[j]);
    emit swapBars(i, j);
    if (!stepDelay())
        return;

    emit barStateChanged(i, BarState::Default);
    emit barStateChanged(j, BarState::Default);
}

void SortWorker::slideElement(int fromIdx, int toIdx)
{
    if (fromIdx == toIdx || isCancelled())
        return;

    int steps = std::abs(fromIdx - toIdx);
    m_swaps += steps;
    emit statsUpdated(m_comparisons, m_swaps);

    emit barStateChanged(fromIdx, BarState::Swapping);
    emit barStateChanged(toIdx, BarState::Swapping);
    if (!stepDelay())
        return;

    int step = (toIdx > fromIdx) ? 1 : -1;
    int cur = fromIdx;
    while (cur != toIdx) {
        std::swap(m_arr[cur], m_arr[cur + step]);
        cur += step;
    }
    emit slideBar(fromIdx, toIdx);
    if (!stepDelay())
        return;

    emit barStateChanged(toIdx, BarState::Default);
    if (toIdx + 1 < static_cast<int>(m_arr.size()))
        emit barStateChanged(toIdx + 1, BarState::Default);
}

void SortWorker::bubbleSort()
{
    const int n = static_cast<int>(m_arr.size());
    for (int i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (int j = 0; j < n - i - 1; ++j) {
            if (isCancelled())
                return;
            compare(j, j + 1);
            if (isCancelled())
                return;
            if (m_arr[j] > m_arr[j + 1]) {
                swapElements(j, j + 1);
                swapped = true;
            }
        }
        emit barStateChanged(n - 1 - i, BarState::Sorted);
        if (!swapped) {
            for (int k = 0; k < n - 1 - i; ++k)
                emit barStateChanged(k, BarState::Sorted);
            return;
        }
    }
    if (n > 0)
        emit barStateChanged(0, BarState::Sorted);
}

void SortWorker::selectionSort()
{
    const int n = static_cast<int>(m_arr.size());
    for (int i = 0; i < n - 1; ++i) {
        int minIdx = i;
        emit barStateChanged(i, BarState::Pivot);

        for (int j = i + 1; j < n; ++j) {
            if (isCancelled()) {
                emit barStateChanged(i, BarState::Default);
                emit barStateChanged(minIdx, BarState::Default);
                return;
            }

            ++m_comparisons;
            emit statsUpdated(m_comparisons, m_swaps);
            emit barStateChanged(j, BarState::Comparing);
            if (!stepDelay())
                return;

            if (m_arr[j] < m_arr[minIdx]) {
                if (minIdx != i)
                    emit barStateChanged(minIdx, BarState::Default);
                minIdx = j;
                emit barStateChanged(minIdx, BarState::Pivot);
            } else {
                emit barStateChanged(j, BarState::Default);
            }
        }

        if (minIdx != i) {
            swapElements(i, minIdx);
            emit barStateChanged(minIdx, BarState::Default);
        }
        emit barStateChanged(i, BarState::Sorted);
    }
    if (n > 0)
        emit barStateChanged(n - 1, BarState::Sorted);
}

void SortWorker::insertionSort()
{
    const int n = static_cast<int>(m_arr.size());
    for (int i = 1; i < n; ++i) {
        int j = i - 1;
        emit barStateChanged(i, BarState::Pivot);
        if (!stepDelay())
            return;

        while (j >= 0) {
            if (isCancelled())
                return;

            ++m_comparisons;
            emit statsUpdated(m_comparisons, m_swaps);
            emit barStateChanged(j, BarState::Comparing);
            if (!stepDelay())
                return;

            if (m_arr[j] > m_arr[j + 1]) {
                emit barStateChanged(j, BarState::Default);
                swapElements(j, j + 1);
                emit barStateChanged(j, BarState::Pivot);
                --j;
            } else {
                emit barStateChanged(j, BarState::Default);
                break;
            }
        }
        emit barStateChanged(j + 1, BarState::Default);
    }
}

void SortWorker::merge(int start, int mid, int end)
{
    int start1 = start;
    int start2 = mid + 1;

    ++m_comparisons;
    emit statsUpdated(m_comparisons, m_swaps);
    if (m_arr[mid] <= m_arr[start2])
        return;

    while (start1 <= mid && start2 <= end) {
        if (isCancelled())
            return;

        compare(start1, start2);
        if (isCancelled())
            return;

        if (m_arr[start1] <= m_arr[start2]) {
            ++start1;
        } else {
            slideElement(start2, start1);
            ++start1;
            ++mid;
            ++start2;
        }
    }
}

void SortWorker::mergeSort(int start, int end)
{
    if (isCancelled() || start >= end)
        return;

    int mid = start + (end - start) / 2;
    mergeSort(start, mid);
    mergeSort(mid + 1, end);
    merge(start, mid, end);
}

void SortWorker::quickSort(int start, int end)
{
    if (isCancelled() || start > end)
        return;

    if (start == end) {
        emit barStateChanged(start, BarState::Sorted);
        return;
    }

    int left = start;
    int pivot = m_arr[end];
    emit barStateChanged(end, BarState::Pivot);

    for (int i = start; i < end; ++i) {
        if (isCancelled()) {
            emit barStateChanged(end, BarState::Default);
            return;
        }

        compare(left, i);
        if (isCancelled())
            return;

        if (m_arr[i] < pivot) {
            swapElements(left, i);
            ++left;
        }
    }

    emit barStateChanged(end, BarState::Default);
    swapElements(left, end);
    emit barStateChanged(left, BarState::Sorted);

    quickSort(start, left - 1);
    quickSort(left + 1, end);
}

void SortWorker::heapify(int parent, int n)
{
    if (isCancelled())
        return;

    int largest = parent;
    int left = 2 * parent + 1;
    int right = 2 * parent + 2;

    emit barStateChanged(parent, BarState::Pivot);
    if (left < n)
        emit barStateChanged(left, BarState::Comparing);
    if (right < n)
        emit barStateChanged(right, BarState::Comparing);

    if (!stepDelay())
        return;

    if (left < n) {
        ++m_comparisons;
        if (m_arr[left] > m_arr[largest])
            largest = left;
    }
    if (right < n) {
        ++m_comparisons;
        if (m_arr[right] > m_arr[largest])
            largest = right;
    }
    emit statsUpdated(m_comparisons, m_swaps);

    emit barStateChanged(parent, BarState::Default);
    if (left < n)
        emit barStateChanged(left, BarState::Default);
    if (right < n)
        emit barStateChanged(right, BarState::Default);

    if (largest != parent) {
        swapElements(parent, largest);
        heapify(largest, n);
    }
}

void SortWorker::heapSort()
{
    const int n = static_cast<int>(m_arr.size());
    for (int i = n / 2 - 1; i >= 0; --i) {
        if (isCancelled())
            return;
        heapify(i, n);
    }

    for (int i = n - 1; i > 0; --i) {
        if (isCancelled())
            return;
        swapElements(0, i);
        emit barStateChanged(i, BarState::Sorted);
        heapify(0, i);
    }
    if (n > 0)
        emit barStateChanged(0, BarState::Sorted);
}

void SortWorker::playCompletionSweep()
{
    const int n = static_cast<int>(m_arr.size());
    if (n == 0)
        return;

    const int sweepDelay = std::clamp(450 / n, 3, 25);
    for (int i = 0; i < n; ++i) {
        if (isCancelled())
            return;
        emit barStateChanged(i, BarState::Sorted);
        sleepMs(sweepDelay);
    }
}
