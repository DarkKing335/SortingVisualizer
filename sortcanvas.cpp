#include "sortcanvas.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <algorithm>
#include <cmath>

SortCanvas::SortCanvas(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(260);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
}

bool SortCanvas::inRange(int i) const
{
    return i >= 0 && i < static_cast<int>(m_values.size());
}

void SortCanvas::setData(const std::vector<int> &values)
{
    m_values = values;
    m_states.assign(m_values.size(), BarState::Default);
    m_maxValue = 1;
    for (int v : m_values) {
        if (v > m_maxValue)
            m_maxValue = v;
    }
    update();
}

void SortCanvas::swapBars(int i, int j)
{
    if (!inRange(i) || !inRange(j) || i == j)
        return;

    std::swap(m_values[i], m_values[j]);
    std::swap(m_states[i], m_states[j]);
    update();
}

void SortCanvas::slideBar(int fromIdx, int toIdx)
{
    if (!inRange(fromIdx) || !inRange(toIdx) || fromIdx == toIdx)
        return;

    int step = (toIdx > fromIdx) ? 1 : -1;
    int cur = fromIdx;
    while (cur != toIdx) {
        std::swap(m_values[cur], m_values[cur + step]);
        std::swap(m_states[cur], m_states[cur + step]);
        cur += step;
    }
    update();
}

void SortCanvas::setBarState(int i, BarState state)
{
    if (!inRange(i))
        return;

    if (m_states[i] != state) {
        m_states[i] = state;
        update();
    }
}

void SortCanvas::setAllStates(BarState state)
{
    std::fill(m_states.begin(), m_states.end(), state);
    update();
}

std::pair<QColor, QColor> SortCanvas::colorsForState(BarState state)
{
    switch (state) {
    case BarState::Comparing:
        return {QColor(251, 191, 36), QColor(217, 119, 6)};   // Amber
    case BarState::Swapping:
        return {QColor(251, 113, 133), QColor(225, 29, 72)};  // Coral Rose
    case BarState::Pivot:
        return {QColor(192, 132, 252), QColor(147, 51, 234)}; // Violet
    case BarState::Sorted:
        return {QColor(52, 211, 153), QColor(5, 150, 105)};   // Emerald
    case BarState::Default:
    default:
        return {QColor(56, 189, 248), QColor(2, 132, 199)};   // Sky Blue
    }
}

void SortCanvas::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF bounds = rect();

    // Background card
    QPainterPath bgPath;
    bgPath.addRoundedRect(bounds.adjusted(0.5, 0.5, -0.5, -0.5), 12.0, 12.0);
    painter.fillPath(bgPath, QColor(15, 23, 42)); // #0F172A
    painter.setPen(QPen(QColor(30, 41, 59), 1.0));
    painter.drawPath(bgPath);

    const double padX = 18.0;
    const double padTop = 26.0;
    const double padBottom = 18.0;

    const double plotWidth = bounds.width() - 2.0 * padX;
    const double plotHeight = bounds.height() - padTop - padBottom;
    const double bottomY = bounds.height() - padBottom;

    if (plotWidth <= 0 || plotHeight <= 0)
        return;

    // Subtle horizontal grid lines for height comparison
    QPen gridPen(QColor(148, 163, 184, 24), 1.0, Qt::DashLine);
    painter.setPen(gridPen);
    for (int step = 1; step <= 4; ++step) {
        double y = bottomY - (plotHeight * step / 4.0);
        painter.drawLine(QPointF(padX, y), QPointF(padX + plotWidth, y));
    }

    // Baseline
    painter.setPen(QPen(QColor(51, 65, 85), 1.5));
    painter.drawLine(QPointF(padX, bottomY), QPointF(padX + plotWidth, bottomY));

    const int n = static_cast<int>(m_values.size());
    if (n == 0)
        return;

    const double slotWidth = plotWidth / static_cast<double>(n);
    double gap = 0.0;
    if (slotWidth >= 14.0)
        gap = 3.0;
    else if (slotWidth >= 6.0)
        gap = 1.5;
    else if (slotWidth >= 3.0)
        gap = 0.8;

    const double barWidth = std::max(1.0, slotWidth - gap);
    const bool showLabels = (barWidth >= 22.0);
    const double cornerRadius = (barWidth >= 4.0) ? std::min(4.0, barWidth / 2.5) : 0.0;

    if (showLabels) {
        QFont labelFont = painter.font();
        labelFont.setPixelSize(barWidth >= 32.0 ? 11 : 9);
        labelFont.setWeight(QFont::DemiBold);
        painter.setFont(labelFont);
    }

    for (int i = 0; i < n; ++i) {
        const double ratio = static_cast<double>(m_values[i]) / static_cast<double>(m_maxValue);
        const double barHeight = std::max(4.0, ratio * (plotHeight - 4.0));
        const double x = padX + i * slotWidth + gap * 0.5;
        const double y = bottomY - barHeight;

        const QRectF barRect(x, y, barWidth, barHeight);
        const auto [topColor, bottomColor] = colorsForState(m_states[i]);

        QLinearGradient grad(barRect.topLeft(), barRect.bottomLeft());
        grad.setColorAt(0.0, topColor);
        grad.setColorAt(1.0, bottomColor);

        if (cornerRadius > 0.0) {
            QPainterPath barPath;
            barPath.moveTo(barRect.bottomLeft());
            barPath.lineTo(barRect.left(), barRect.top() + cornerRadius);
            barPath.quadTo(barRect.topLeft(), QPointF(barRect.left() + cornerRadius, barRect.top()));
            barPath.lineTo(barRect.right() - cornerRadius, barRect.top());
            barPath.quadTo(barRect.topRight(), QPointF(barRect.right(), barRect.top() + cornerRadius));
            barPath.lineTo(barRect.bottomRight());
            barPath.closeSubpath();

            painter.fillPath(barPath, grad);

            if (m_states[i] == BarState::Comparing ||
                m_states[i] == BarState::Swapping ||
                m_states[i] == BarState::Pivot) {
                painter.setPen(QPen(topColor.lighter(130), 1.2));
                painter.drawPath(barPath);
            }
        } else {
            painter.fillRect(barRect, grad);
        }

        if (showLabels) {
            painter.setPen(QColor(226, 232, 240));
            const QRectF textRect(x - 4.0, y - 18.0, barWidth + 8.0, 16.0);
            painter.drawText(textRect, Qt::AlignCenter, QString::number(m_values[i]));
        }
    }
}
