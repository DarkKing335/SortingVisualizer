#ifndef SORTCANVAS_H
#define SORTCANVAS_H

#include <QWidget>
#include <utility>
#include <vector>

enum class BarState {
    Default,
    Comparing,
    Swapping,
    Pivot,
    Sorted
};

class SortCanvas : public QWidget
{
    Q_OBJECT

public:
    explicit SortCanvas(QWidget *parent = nullptr);

    void setData(const std::vector<int> &values);
    void swapBars(int i, int j);
    void slideBar(int fromIdx, int toIdx);
    void setBarState(int i, BarState state);
    void setAllStates(BarState state);

    const std::vector<int> &values() const { return m_values; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    std::vector<int> m_values;
    std::vector<BarState> m_states;
    int m_maxValue = 1;

    bool inRange(int i) const;
    static std::pair<QColor, QColor> colorsForState(BarState state);
};

#endif // SORTCANVAS_H
