#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMetaType>
#include <QRandomGenerator>
#include <algorithm>
#include <numeric>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("Sorting Visualizer");
    resize(1120, 680);

    qRegisterMetaType<BarState>("BarState");
    qRegisterMetaType<std::vector<int>>("std::vector<int>");

    m_canvas = new SortCanvas(this);
    ui->canvasContainerLayout->addWidget(m_canvas);

    setupLegend();
    applyTheme();

    // Initialize controls
    ui->columnCountSpin->setValue(m_columnCount);
    ui->delaySlider->setValue(m_delayMs);
    ui->delayValueLabel->setText(QString("%1 ms").arg(m_delayMs));
    ui->algorithmCombo->setCurrentIndex(0);
    updateAlgorithmInfo(0);
    setRunningState(false);

    // Setup worker thread
    m_worker = new SortWorker();
    m_worker->moveToThread(&m_workerThread);

    connect(&m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &MainWindow::startVisualize, m_worker, &SortWorker::visualize);
    connect(m_worker, &SortWorker::swapBars, m_canvas, &SortCanvas::swapBars);
    connect(m_worker, &SortWorker::slideBar, m_canvas, &SortCanvas::slideBar);
    connect(m_worker, &SortWorker::barStateChanged, m_canvas, &SortCanvas::setBarState);
    connect(m_worker, &SortWorker::allStatesChanged, m_canvas, &SortCanvas::setAllStates);
    connect(m_worker, &SortWorker::statsUpdated, this, &MainWindow::onStatsUpdated);
    connect(m_worker, &SortWorker::finished, this, &MainWindow::onSortFinished);

    // Connect UI signals
    connect(ui->sortBtn, &QPushButton::clicked, this, &MainWindow::onSortClicked);
    connect(ui->pauseBtn, &QPushButton::clicked, this, &MainWindow::onPauseClicked);
    connect(ui->stopBtn, &QPushButton::clicked, this, &MainWindow::onStopClicked);
    connect(ui->shuffleBtn, &QPushButton::clicked, this, &MainWindow::onShuffleClicked);
    connect(ui->columnCountSpin, &QSpinBox::valueChanged, this, &MainWindow::onColumnCountChanged);
    connect(ui->delaySlider, &QSlider::valueChanged, this, &MainWindow::onDelayChanged);
    connect(ui->algorithmCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onAlgorithmChanged);

    m_workerThread.start();
    generateData();
}

MainWindow::~MainWindow()
{
    m_workerThread.requestInterruption();
    m_workerThread.quit();
    m_workerThread.wait();
    delete ui;
}

void MainWindow::setupLegend()
{
    struct LegendItem {
        QString label;
        QString colorHex;
    };

    const std::vector<LegendItem> items = {
        {"Default", "#38BDF8"},
        {"Comparing", "#FBBF24"},
        {"Swapping", "#FB7185"},
        {"Pivot / Key", "#C084FC"},
        {"Sorted", "#34D399"},
    };

    for (const auto &item : items) {
        auto *dot = new QFrame(this);
        dot->setFixedSize(12, 12);
        dot->setStyleSheet(QString("background-color: %1; border-radius: 6px;").arg(item.colorHex));

        auto *text = new QLabel(item.label, this);
        text->setStyleSheet("color: #CBD5E1; font-size: 12px; font-weight: 500;");

        auto *pillLayout = new QHBoxLayout();
        pillLayout->setContentsMargins(0, 0, 0, 0);
        pillLayout->setSpacing(6);
        pillLayout->addWidget(dot);
        pillLayout->addWidget(text);

        auto *pill = new QWidget(this);
        pill->setLayout(pillLayout);
        ui->legendLayout->addWidget(pill);
    }
    ui->legendLayout->addStretch();
}

void MainWindow::applyTheme()
{
    setStyleSheet(R"(
        QMainWindow, QWidget#centralwidget {
            background-color: #0B1120;
            color: #F8FAFC;
            font-family: "Segoe UI", sans-serif;
        }
        QFrame#controlCard, QFrame#statsCard {
            background-color: #111827;
            border: 1px solid #1E293B;
            border-radius: 10px;
        }
        QLabel {
            color: #CBD5E1;
            font-size: 13px;
        }
        QLabel#complexityLabel {
            color: #94A3B8;
            font-size: 12px;
        }
        QLabel#statusLabel {
            color: #38BDF8;
            font-weight: 600;
            font-size: 13px;
        }
        QComboBox, QSpinBox {
            background-color: #1E293B;
            color: #F8FAFC;
            border: 1px solid #334155;
            border-radius: 6px;
            padding: 5px 10px;
            min-height: 24px;
            font-size: 13px;
        }
        QComboBox:hover, QSpinBox:hover {
            border-color: #38BDF8;
        }
        QComboBox:disabled, QSpinBox:disabled {
            color: #64748B;
            background-color: #0F172A;
        }
        QComboBox::drop-down {
            border: none;
            width: 20px;
        }
        QComboBox QAbstractItemView {
            background-color: #1E293B;
            color: #F8FAFC;
            selection-background-color: #0284C7;
            border: 1px solid #334155;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: #1E293B;
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal {
            background: #38BDF8;
            border-radius: 3px;
        }
        QSlider::handle:horizontal {
            background: #F8FAFC;
            border: 2px solid #38BDF8;
            width: 14px;
            height: 14px;
            margin: -5px 0;
            border-radius: 8px;
        }
        QPushButton {
            background-color: #1E293B;
            color: #F8FAFC;
            border: 1px solid #334155;
            border-radius: 7px;
            padding: 7px 16px;
            font-size: 13px;
            font-weight: 600;
        }
        QPushButton:hover:enabled {
            background-color: #334155;
        }
        QPushButton:disabled {
            background-color: #0F172A;
            color: #475569;
            border-color: #1E293B;
        }
        QPushButton#sortBtn {
            background-color: #0284C7;
            border-color: #0EA5E9;
        }
        QPushButton#sortBtn:hover:enabled {
            background-color: #0EA5E9;
        }
        QPushButton#pauseBtn {
            background-color: #B45309;
            border-color: #D97706;
        }
        QPushButton#pauseBtn:hover:enabled {
            background-color: #D97706;
        }
        QPushButton#stopBtn {
            background-color: #BE123C;
            border-color: #E11D48;
        }
        QPushButton#stopBtn:hover:enabled {
            background-color: #E11D48;
        }
    )");
}

void MainWindow::generateData()
{
    std::vector<int> values(m_columnCount);
    std::iota(values.begin(), values.end(), 1);

    // Shuffle using Fisher-Yates with QRandomGenerator
    auto *rng = QRandomGenerator::global();
    for (int i = m_columnCount - 1; i > 0; --i) {
        int j = rng->bounded(i + 1);
        std::swap(values[i], values[j]);
    }

    m_canvas->setData(values);
    onStatsUpdated(0, 0);
    ui->statusLabel->setText("Ready");
    ui->statusLabel->setStyleSheet("color: #38BDF8; font-weight: 600;");
}

void MainWindow::setRunningState(bool running)
{
    m_isRunning = running;
    ui->sortBtn->setEnabled(!running);
    ui->shuffleBtn->setEnabled(!running);
    ui->columnCountSpin->setEnabled(!running);
    ui->algorithmCombo->setEnabled(!running);

    ui->pauseBtn->setEnabled(running);
    ui->stopBtn->setEnabled(running);
    if (!running) {
        ui->pauseBtn->setText("Pause");
    }
}

void MainWindow::updateAlgorithmInfo(int index)
{
    static const char *infos[] = {
        "Bubble Sort  •  Best: O(n)  •  Avg: O(n²)  •  Worst: O(n²)  •  Space: O(1)",
        "Selection Sort  •  Best: O(n²)  •  Avg: O(n²)  •  Worst: O(n²)  •  Space: O(1)",
        "Insertion Sort  •  Best: O(n)  •  Avg: O(n²)  •  Worst: O(n²)  •  Space: O(1)",
        "Merge Sort  •  Best: O(n log n)  •  Avg: O(n log n)  •  Worst: O(n log n)  •  Space: O(1) in-place slide",
        "Quick Sort  •  Best: O(n log n)  •  Avg: O(n log n)  •  Worst: O(n²)  •  Space: O(log n)",
        "Heap Sort  •  Best: O(n log n)  •  Avg: O(n log n)  •  Worst: O(n log n)  •  Space: O(1)",
    };

    if (index >= 0 && index < 6) {
        ui->complexityLabel->setText(infos[index]);
    }
}

void MainWindow::onSortClicked()
{
    if (m_isRunning)
        return;

    if (!m_workerThread.isRunning())
        m_workerThread.start();

    setRunningState(true);
    ui->statusLabel->setText("Sorting...");
    ui->statusLabel->setStyleSheet("color: #FBBF24; font-weight: 600;");

    emit startVisualize(ui->algorithmCombo->currentIndex(), m_delayMs, m_canvas->values());
}

void MainWindow::onPauseClicked()
{
    if (!m_isRunning)
        return;

    bool nextPaused = !m_worker->isPaused();
    m_worker->setPaused(nextPaused);
    ui->pauseBtn->setText(nextPaused ? "Resume" : "Pause");
    ui->statusLabel->setText(nextPaused ? "Paused" : "Sorting...");
    ui->statusLabel->setStyleSheet(nextPaused
                                       ? "color: #C084FC; font-weight: 600;"
                                       : "color: #FBBF24; font-weight: 600;");
}

void MainWindow::onStopClicked()
{
    if (!m_isRunning)
        return;

    ui->stopBtn->setEnabled(false);
    ui->pauseBtn->setEnabled(false);
    m_worker->setPaused(false);
    m_workerThread.requestInterruption();
    m_workerThread.quit();
    m_workerThread.wait();

    // Recreate worker cleanly for next run
    m_worker = new SortWorker();
    m_worker->moveToThread(&m_workerThread);
    connect(&m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(this, &MainWindow::startVisualize, m_worker, &SortWorker::visualize);
    connect(m_worker, &SortWorker::swapBars, m_canvas, &SortCanvas::swapBars);
    connect(m_worker, &SortWorker::slideBar, m_canvas, &SortCanvas::slideBar);
    connect(m_worker, &SortWorker::barStateChanged, m_canvas, &SortCanvas::setBarState);
    connect(m_worker, &SortWorker::allStatesChanged, m_canvas, &SortCanvas::setAllStates);
    connect(m_worker, &SortWorker::statsUpdated, this, &MainWindow::onStatsUpdated);
    connect(m_worker, &SortWorker::finished, this, &MainWindow::onSortFinished);

    m_workerThread.start();
    m_canvas->setAllStates(BarState::Default);
    setRunningState(false);
    ui->statusLabel->setText("Stopped");
    ui->statusLabel->setStyleSheet("color: #FB7185; font-weight: 600;");
}

void MainWindow::onShuffleClicked()
{
    if (!m_isRunning)
        generateData();
}

void MainWindow::onColumnCountChanged(int count)
{
    m_columnCount = count;
    if (!m_isRunning)
        generateData();
}

void MainWindow::onDelayChanged(int delayMs)
{
    m_delayMs = delayMs;
    ui->delayValueLabel->setText(QString("%1 ms").arg(delayMs));
    if (m_worker)
        m_worker->setDelayMs(delayMs);
}

void MainWindow::onAlgorithmChanged(int index)
{
    updateAlgorithmInfo(index);
}

void MainWindow::onStatsUpdated(int comparisons, int swaps)
{
    ui->comparisonsLabel->setText(QString("Comparisons: %1").arg(comparisons));
    ui->swapsLabel->setText(QString("Swaps: %1").arg(swaps));
}

void MainWindow::onSortFinished(bool completed)
{
    setRunningState(false);
    if (completed) {
        ui->statusLabel->setText("Completed");
        ui->statusLabel->setStyleSheet("color: #34D399; font-weight: 600;");
    }
}
