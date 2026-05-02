#include "MainWindow.h"

#include <QApplication>
#include <QDateTime>
#include <QHeaderView>
#include <QPainter>
#include <QFont>
#include <QScrollBar>
#include <iostream>
#include <functional>

// ════════════════════════════════════════════════════════════════════════════
//  GridWidget Implementation
// ════════════════════════════════════════════════════════════════════════════

GridWidget::GridWidget(QWidget *parent) : QWidget(parent) {
    setMinimumSize(280, 280);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setStyleSheet(QString("background-color: %1; border: 1px solid %2; border-radius: 2px;")
                      .arg(Pal::Ink).arg(Pal::Border));
}

void GridWidget::setGrid(const std::vector<std::vector<int>> &grid, const Projections &proj) {
    m_grid    = grid;
    m_proj    = proj;
    m_hasData = true;
    update();
}

void GridWidget::clear() {
    m_grid.clear();
    m_hasData = false;
    update();
}

void GridWidget::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    p.fillRect(rect(), QColor(Pal::Ink));

    p.setPen(QColor(Pal::Border));
    for (int x = 0; x < width(); x += 20)
        for (int y = 0; y < height(); y += 20)
            p.drawPoint(x, y);

    if (!m_hasData) {
        p.setPen(QColor(Pal::Muted));
        QFont f("Courier New", 9);
        p.setFont(f);
        p.drawText(rect(), Qt::AlignCenter, "No grid loaded");
        return;
    }

    const int n = static_cast<int>(m_grid.size());

    QFont monoFont("Courier New", 9);
    p.setFont(monoFont);
    const QFontMetrics fm = p.fontMetrics();
    const int fh = fm.height();
    const int fw = fm.horizontalAdvance("00") + 8;

    const int padLeft   = 10;
    const int padTop    = 10;
    const int padRight  = fw + 10;
    const int padBottom = fh + 10;

    const int gridAreaW = width()  - padLeft - padRight;
    const int gridAreaH = height() - padTop  - padBottom;

    if (gridAreaW <= 0 || gridAreaH <= 0) return;

    const int spacing   = 2;
    const int cellTotal = std::max(4, std::min(gridAreaW, gridAreaH) / n);
    const int cellSz    = std::max(3, cellTotal - spacing);

    const int blockW = n * cellTotal;
    const int blockH = n * cellTotal;
    const int ox = padLeft + (gridAreaW - blockW) / 2;
    const int oy = padTop  + (gridAreaH - blockH) / 2;

    for (int row = 0; row < n; ++row) {
        for (int col = 0; col < n; ++col) {
            int cx = ox + col * cellTotal;
            int cy = oy + row * cellTotal;
            QRect cell(cx, cy, cellSz, cellSz);

            if (m_grid[row][col] == 1) {
                p.fillRect(cell, QColor(Pal::Amber));
                p.setPen(QPen(QColor("#fbbf24"), 0.5));
                p.drawRect(cell.adjusted(1, 1, -1, -1));
            } else {
                p.fillRect(cell, QColor("#1a1e22"));
                p.setPen(QPen(QColor(Pal::Border), 0.5));
                p.drawRect(cell);
            }
        }
    }

    p.setPen(QColor(Pal::Red));
    const int rowLabelX = ox + blockW + 6;
    for (int row = 0; row < n; ++row) {
        int cy = oy + row * cellTotal + (cellSz + fm.ascent()) / 2 - 1;
        p.drawText(QPoint(rowLabelX, cy), QString::number(m_proj.row_sums[row]));
    }

    p.setPen(QColor(Pal::Blue));
    const int colLabelY = oy + blockH + fm.ascent() + 4;
    for (int col = 0; col < n; ++col) {
        QString txt = QString::number(m_proj.col_sums[col]);
        int cx = ox + col * cellTotal + (cellSz - fm.horizontalAdvance(txt)) / 2;
        p.drawText(QPoint(cx, colLabelY), txt);
    }
}

// ════════════════════════════════════════════════════════════════════════════
//  PaneHeader Implementation
// ════════════════════════════════════════════════════════════════════════════

PaneHeader::PaneHeader(const QString &tag, const QString &title, QWidget *parent)
    : QWidget(parent) {
    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 10);
    layout->setSpacing(10);

    auto *tagLabel = new QLabel(tag, this);
    tagLabel->setStyleSheet(
        QString("font-family: 'Courier New'; font-size: 10px; font-weight: 600;"
                "letter-spacing: 2px; color: %1;"
                "background: rgba(245,158,11,0.1);"
                "border: 1px solid %2;"
                "padding: 3px 8px; border-radius: 2px; text-transform: uppercase;")
            .arg(Pal::Amber).arg(Pal::AmberDim));

    auto *titleLabel = new QLabel(title, this);
    titleLabel->setStyleSheet(
        QString("font-family: 'Courier New'; font-size: 13px; color: %1; letter-spacing: 1px;")
            .arg(Pal::TextBright));

    layout->addWidget(tagLabel);
    layout->addWidget(titleLabel);
    layout->addStretch();
    setStyleSheet(QString("border-bottom: 1px solid %1;").arg(Pal::Border));
    setFixedHeight(44);
}

// ════════════════════════════════════════════════════════════════════════════
//  MainWindow Implementation
// ════════════════════════════════════════════════════════════════════════════

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Discrete Tomography Benchmarking Lab");
    resize(1040, 640);
    setupStyles();
    setupUi();
}

MainWindow::~MainWindow() {}

void MainWindow::setupStyles() {
    setStyleSheet(QString(
        "QMainWindow, QWidget#central { background-color: %1; }"
        "QSpinBox, QDoubleSpinBox {"
        "  background: %2; border: 1px solid %3; color: %4;"
        "  font-family: 'Courier New'; font-size: 13px;"
        "  padding: 6px 10px; border-radius: 2px; }"
        "QSpinBox:focus, QDoubleSpinBox:focus { border-color: %5; }"
        "QSpinBox::up-button, QSpinBox::down-button { width: 16px; background: %3; border: none; }"
        "QSlider::groove:horizontal {"
        "  background: %3; height: 3px; border-radius: 2px; }"
        "QSlider::handle:horizontal {"
        "  background: %5; width: 14px; height: 14px; margin: -6px 0;"
        "  border-radius: 7px; }"
        "QSlider::sub-page:horizontal { background: %5; border-radius: 2px; }"
        "QTableWidget {"
        "  background: %6; border: 1px solid %3; border-radius: 2px;"
        "  gridline-color: rgba(42,47,53,0.6);"
        "  font-family: 'Courier New'; font-size: 11px; color: %4; }"
        "QHeaderView::section {"
        "  background: %2; color: %7; font-family: 'Courier New';"
        "  font-size: 10px; letter-spacing: 2px; text-transform: uppercase;"
        "  padding: 7px 10px; border: none; border-bottom: 1px solid %3; }"
        "QTableWidget::item { padding: 6px 10px; }"
        "QTableWidget::item:selected { background: rgba(245,158,11,0.15); color: %8; }"
        "QTextEdit {"
        "  background: %6; border: 1px solid %3; border-radius: 2px;"
        "  font-family: 'Courier New'; font-size: 11px; color: %7;"
        "  padding: 8px; }"
        "QScrollBar:vertical { background: %1; width: 8px; }"
        "QScrollBar::handle:vertical { background: %3; border-radius: 4px; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
        "QComboBox { background: %2; border: 1px solid %3; color: %4; font-family: 'Courier New'; font-size: 11px; padding: 4px; border-radius: 2px; }"
        "QLabel { color: %4; font-family: 'IBM Plex Sans', 'Segoe UI', sans-serif; }"
    )
    .arg(Pal::Surface)
    .arg(Pal::Card)
    .arg(Pal::Border)
    .arg(Pal::TextBody)
    .arg(Pal::Amber)
    .arg(Pal::Ink)
    .arg(Pal::Dim)
    .arg(Pal::TextBright)
    );
}

void MainWindow::setupUi() {
    auto *central = new QWidget(this);
    central->setObjectName("central");
    setCentralWidget(central);

    auto *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(1);

    mainLayout->addWidget(buildLeftPane(), 1);
    mainLayout->addWidget(buildRightPane(), 1);
}

QWidget* MainWindow::buildLeftPane() {
    auto *pane = new QWidget;
    pane->setStyleSheet(QString("background: %1;").arg(Pal::Panel));
    auto *layout = new QVBoxLayout(pane);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    layout->addWidget(new PaneHeader("Module A", "Simulation & Projection", pane));

    auto *ctrlRow = new QHBoxLayout;
    ctrlRow->setSpacing(16);

    auto *sizeBlock = new QVBoxLayout;
    auto *sizeLabel = new QLabel("GRID SIZE (N×N)", pane);
    sizeLabel->setStyleSheet("font-family: 'Courier New'; font-size: 10px;"
                             "letter-spacing: 2px; color: " + QString(Pal::Dim) + ";");
    
    // Corrected variable name below
    m_gridSizeSpin = new QSpinBox(pane);
    m_gridSizeSpin->setRange(2, 30);
    m_gridSizeSpin->setValue(6);
    m_gridSizeSpin->setFixedHeight(34);
    
    sizeBlock->addWidget(sizeLabel);
    sizeBlock->addWidget(m_gridSizeSpin);

    auto *densBlock = new QVBoxLayout;
    auto *densTopRow = new QHBoxLayout;
    auto *densLabel = new QLabel("DENSITY", pane);
    densLabel->setStyleSheet("font-family: 'Courier New'; font-size: 10px;"
                             "letter-spacing: 2px; color: " + QString(Pal::Dim) + ";");
    m_densityValLabel = new QLabel("0.30", pane);
    m_densityValLabel->setStyleSheet("font-family: 'Courier New'; font-size: 12px;"
                                     "font-weight: 600; color: " + QString(Pal::Amber) + ";");
    densTopRow->addWidget(densLabel);
    densTopRow->addStretch();
    densTopRow->addWidget(m_densityValLabel);

    m_densitySlider = new QSlider(Qt::Horizontal, pane);
    m_densitySlider->setRange(0, 100);
    m_densitySlider->setValue(30);
    m_densitySlider->setFixedHeight(20);

    densBlock->addLayout(densTopRow);
    densBlock->addWidget(m_densitySlider);

    ctrlRow->addLayout(sizeBlock, 0);
    ctrlRow->addLayout(densBlock, 1);
    layout->addLayout(ctrlRow);

    m_gridWidget = new GridWidget(pane);
    layout->addWidget(m_gridWidget, 1);

    // Algorithm drop-down selector
    auto *algoRow = new QHBoxLayout;
    auto *algoLabel = new QLabel("ALGORITHM", pane);
    algoLabel->setStyleSheet("font-family: 'Courier New'; font-size: 9px; letter-spacing: 1px; color: " + QString(Pal::Dim) + ";");
    
    m_algoCombo = new QComboBox(pane);
    m_algoCombo->addItems({"1. Blind D&C", "2. High Probability", "3. Low Probability"});
    m_algoCombo->setFixedHeight(28);
    
    algoRow->addWidget(algoLabel);
    algoRow->addWidget(m_algoCombo, 1);
    layout->addLayout(algoRow);

    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);

    m_btnGenerate = new QPushButton("▶  Generate Grid", pane);
    m_btnGenerate->setFixedHeight(36);
    m_btnGenerate->setStyleSheet(
        QString("QPushButton { background: %1; color: %2; border: none; border-radius: 2px;"
                "  font-family: 'Courier New'; font-size: 11px; font-weight: 600; letter-spacing: 2px; }"
                "QPushButton:hover { background: #fbbf24; }")
            .arg(Pal::Amber).arg(Pal::Ink));

    m_btnVisualize = new QPushButton("🔍 Visualize", pane);
    m_btnVisualize->setFixedHeight(36);
    m_btnVisualize->setStyleSheet(
        QString("QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: 2px;"
                "  font-family: 'Courier New'; font-size: 11px; letter-spacing: 1px; }"
                "QPushButton:hover { background: %4; }")
            .arg(Pal::Card).arg(Pal::TextBright).arg(Pal::Border2).arg(Pal::Border));

    btnRow->addWidget(m_btnGenerate, 1);
    btnRow->addWidget(m_btnVisualize);
    layout->addLayout(btnRow);

    auto *stepRow = new QHBoxLayout;
    m_btnNextStep = new QPushButton("Step ➔ Trace Algorithm", pane);
    m_btnNextStep->setFixedHeight(32);
    m_btnNextStep->setEnabled(false);
    m_btnNextStep->setStyleSheet(
        QString("QPushButton { background: %1; color: %2; border: none; border-radius: 2px;"
                "  font-family: 'Courier New'; font-size: 10px; letter-spacing: 1px; }"
                "QPushButton:hover { background: #10b981; }"
                "QPushButton:disabled { background: %3; color: %4; }")
            .arg(Pal::Teal).arg(Pal::Ink).arg(Pal::Card).arg(Pal::Dim));
    stepRow->addWidget(m_btnNextStep);

    m_btnClear = new QPushButton("Clear", pane);
    m_btnClear->setFixedHeight(32);
    m_btnClear->setFixedWidth(80);
    m_btnClear->setStyleSheet(
        QString("QPushButton { background: transparent; color: %1; border: 1px solid %2;"
                "  border-radius: 2px; font-family: 'Courier New'; font-size: 10px; letter-spacing: 1px; }"
                "QPushButton:hover { color: %3; }")
            .arg(Pal::Dim).arg(Pal::Border2).arg(Pal::TextBright));
    stepRow->addWidget(m_btnClear);
    layout->addLayout(stepRow);

    m_scanInfoWidget = new QWidget(pane);
    QSizePolicy sp = m_scanInfoWidget->sizePolicy();
    sp.setRetainSizeWhenHidden(true);
    m_scanInfoWidget->setSizePolicy(sp);
    m_scanInfoWidget->setVisible(false);
    m_scanInfoWidget->setFixedHeight(32);
    auto *scanRow = new QHBoxLayout(m_scanInfoWidget);
    scanRow->setContentsMargins(0, 0, 0, 0);
    scanRow->setSpacing(6);

    auto makeBadge = [&](const QString &prefix, QLabel *&valLabel) -> QWidget* {
        auto *w = new QWidget;
        w->setStyleSheet(QString("background: %1; border: 1px solid %2; border-radius: 2px;")
                             .arg(Pal::Card).arg(Pal::Border));
        auto *h = new QHBoxLayout(w);
        h->setContentsMargins(8, 4, 8, 4);
        h->setSpacing(5);
        auto *pre = new QLabel(prefix);
        pre->setStyleSheet("font-family: 'Courier New'; font-size: 10px; color: " + QString(Pal::Dim) + ";");
        valLabel = new QLabel("—");
        valLabel->setStyleSheet("font-family: 'Courier New'; font-size: 10px; color: " + QString(Pal::Teal) + ";");
        h->addWidget(pre);
        h->addWidget(valLabel);
        return w;
    };

    scanRow->addWidget(makeBadge("Rows", m_scanRowLabel));
    scanRow->addWidget(makeBadge("Cols", m_scanColLabel));
    scanRow->addWidget(makeBadge("Density", m_scanDensLabel));
    scanRow->addStretch();
    layout->addWidget(m_scanInfoWidget);

    connect(m_btnGenerate,   &QPushButton::clicked, this, &MainWindow::onGenerateGrid);
    connect(m_btnClear,      &QPushButton::clicked, this, &MainWindow::onClearGrid);
    connect(m_densitySlider, &QSlider::valueChanged, this, &MainWindow::onDensityChanged);
    connect(m_btnVisualize,  &QPushButton::clicked, this, &MainWindow::onVisualizeAlgo);
    connect(m_btnNextStep,   &QPushButton::clicked, this, &MainWindow::onNextStep);

    return pane;
}

QWidget* MainWindow::buildRightPane() {
    auto *pane = new QWidget;
    pane->setStyleSheet(QString("background: %1;").arg(Pal::Panel));
    auto *layout = new QVBoxLayout(pane);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(12);

    layout->addWidget(new PaneHeader("Module B", "Performance Analysis", pane));

    auto *statGrid = new QHBoxLayout;
    statGrid->setSpacing(8);

    auto makeStat = [&](const QString &label, QLabel *&valLabel) -> QWidget* {
        auto *card = new QWidget;
        card->setStyleSheet(QString("background: %1; border: 1px solid %2; border-radius: 2px;")
                                .arg(Pal::Card).arg(Pal::Border));
        auto *v = new QVBoxLayout(card);
        v->setContentsMargins(12, 10, 12, 10);
        v->setSpacing(4);
        auto *lbl = new QLabel(label);
        lbl->setStyleSheet("font-family: 'Courier New'; font-size: 9px; letter-spacing: 2px;"
                           "text-transform: uppercase; color: " + QString(Pal::Muted) + ";");
        valLabel = new QLabel("—");
        valLabel->setStyleSheet("font-family: 'Courier New'; font-size: 20px; font-weight: 600;"
                                "color: " + QString(Pal::TextBright) + ";");
        v->addWidget(lbl);
        v->addWidget(valLabel);
        return card;
    };

    statGrid->addWidget(makeStat("Avg Time μs", m_statTime));
    statGrid->addWidget(makeStat("Avg Backtracks", m_statBack));
    statGrid->addWidget(makeStat("Success Rate", m_statSucc));
    layout->addLayout(statGrid);

    m_resultsTable = new QTableWidget(3, 4, pane);
    m_resultsTable->setHorizontalHeaderLabels({"Algorithm", "Avg Time μs", "Backtracks", "Success"});
    m_resultsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_resultsTable->verticalHeader()->setVisible(false);
    m_resultsTable->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_resultsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_resultsTable->setSelectionMode(QAbstractItemView::NoSelection);
    m_resultsTable->setFocusPolicy(Qt::NoFocus);
    m_resultsTable->setMinimumHeight(110);
    m_resultsTable->setMaximumHeight(140);
    m_resultsTable->setShowGrid(false);

    const QStringList algoNames = {"1 · Blind D&C", "2 · High Prob", "3 · Low Prob"};
    const QStringList algoColors = {Pal::Blue, Pal::Teal, Pal::Pink};
    for (int r = 0; r < 3; ++r) {
        auto *nameItem = new QTableWidgetItem(algoNames[r]);
        nameItem->setForeground(QColor(algoColors[r]));
        nameItem->setFont(QFont("Courier New", 11));
        m_resultsTable->setItem(r, 0, nameItem);
        for (int c = 1; c < 4; ++c) {
            auto *item = new QTableWidgetItem("—");
            item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            item->setForeground(QColor(Pal::TextBright));
            item->setFont(QFont("Courier New", 11));
            m_resultsTable->setItem(r, c, item);
        }
    }
    layout->addWidget(m_resultsTable);

    m_progressBar = new QProgressBar(pane);
    m_progressBar->setRange(0, 1000);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(false);
    m_progressBar->setMinimumHeight(0);
    m_progressBar->setFixedHeight(4);
    m_progressBar->setStyleSheet(
        QString("QProgressBar { background: %1; border: none; border-radius: 2px;"
                "  max-height: 4px; min-height: 4px; }"
                "QProgressBar::chunk { background: %2; border-radius: 2px; }")
            .arg(Pal::Card).arg(Pal::Amber));
    layout->addWidget(m_progressBar);

    m_btnRun = new QPushButton("▶  Run 1,000 Tests", pane);
    m_btnRun->setFixedHeight(36);
    m_btnRun->setStyleSheet(
        QString("QPushButton { background: %1; color: %2; border: none; border-radius: 2px;"
                "  font-family: 'Courier New'; font-size: 12px; font-weight: 600; letter-spacing: 2px; }"
                "QPushButton:hover { background: #fbbf24; }")
            .arg(Pal::Amber).arg(Pal::Ink));
    layout->addWidget(m_btnRun);

    m_logBox = new QTextEdit(pane);
    m_logBox->setReadOnly(true);
    m_logBox->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_logBox->append(
        QString("<span style='color:%1;font-family:Courier New;font-size:11px;'>"
                "<span style='color:%2;'>00:00</span>&nbsp;"
                "<span style='background:rgba(245,158,11,0.15);color:%3;"
                "padding:1px 5px;border-radius:1px;'>SYS</span>&nbsp;"
                "Ready — select parameters, algorithm, and Visualize."
                "</span>")
            .arg(Pal::TextBody).arg(Pal::Muted).arg(Pal::Amber));
    layout->addWidget(m_logBox);

    connect(m_btnRun, &QPushButton::clicked, this, &MainWindow::onRunBenchmark);
    return pane;
}

void MainWindow::onDensityChanged(int value) {
    m_densityValLabel->setText(QString::number(value / 100.0, 'f', 2));
}

void MainWindow::onGenerateGrid() {
    int size = m_gridSizeSpin->value();
    double density = m_densitySlider->value() / 100.0;

    auto grid = TomographyEngine::generateRandomGrid(size, density);
    auto proj = TomographyEngine::scanImage(grid);
    m_gridWidget->setGrid(grid, proj);

    m_solutionSteps.clear();
    m_currentStepIndex = 0;
    m_btnNextStep->setEnabled(false);

    QString rows, cols;
    for (int v : proj.row_sums) rows += QString::number(v) + " ";
    for (int v : proj.col_sums) cols += QString::number(v) + " ";

    m_scanRowLabel->setText(rows.trimmed());
    m_scanColLabel->setText(cols.trimmed());
    m_scanDensLabel->setText(QString::number(density, 'f', 2));
    m_scanInfoWidget->setVisible(true);

    appendLog(QString("Generated grid: %1×%1, density: %2").arg(size).arg(density), false);
}

void MainWindow::onVisualizeAlgo() {
    int size = m_gridSizeSpin->value();
    double density = m_densitySlider->value() / 100.0;
    int algoIndex = m_algoCombo->currentIndex(); // Gets which item from the ComboBox is selected

    auto grid = TomographyEngine::generateRandomGrid(size, density);
    auto p    = TomographyEngine::scanImage(grid);
    m_gridWidget->setGrid(grid, p);

    m_solutionSteps.clear();
    m_currentStepIndex = 0;

    std::vector<std::vector<int>> currentSimGrid(size, std::vector<int>(size, 0));
    std::vector<Pixel> order;

    // Build ordering dynamically based on the dropdown choice
    if (algoIndex == 0) {
        for (int i = 0; i < size; ++i) {
            for (int j = 0; j < size; ++j) {
                order.push_back({j, i, 0.0});
            }
        }
    } else {
        for (int i = 0; i < size; ++i) {
            for (int j = 0; j < size; ++j) {
                double prob = (double)(p.row_sums[i] + p.col_sums[j]);
                order.push_back({j, i, prob});
            }
        }
        
        if (algoIndex == 1) { // High probability first
            std::sort(order.begin(), order.end(), [](const Pixel& a, const Pixel& b) {
                return a.probability > b.probability;
            });
        } else { // Low probability first
            std::sort(order.begin(), order.end(), [](const Pixel& a, const Pixel& b) {
                return a.probability < b.probability;
            });
        }
    }

    std::vector<int> curr_rows(size, 0);
    std::vector<int> curr_cols(size, 0);

    std::function<void(int)> buildSteps = [&](int index) {
        m_solutionSteps.push_back(currentSimGrid);
        if (index >= order.size()) return;

        Pixel px = order[index];
        if (curr_rows[px.y] < p.row_sums[px.y] && curr_cols[px.x] < p.col_sums[px.x]) {
            currentSimGrid[px.y][px.x] = 1;
            curr_rows[px.y]++;
            curr_cols[px.x]++;
            buildSteps(index + 1);
            curr_rows[px.y]--;
            curr_cols[px.x]--;
        }
        
        currentSimGrid[px.y][px.x] = 0;
        buildSteps(index + 1);
    };

    buildSteps(0);
    appendLog(QString("Visualized %1 variations for algorithm %2").arg(m_solutionSteps.size()).arg(m_algoCombo->currentText()), false);

    if (!m_solutionSteps.empty()) {
        m_btnNextStep->setEnabled(true);
        m_gridWidget->setGrid(m_solutionSteps[0], p);
    }
}

void MainWindow::onNextStep() {
    if (m_solutionSteps.empty()) return;
    
    int size = m_gridSizeSpin->value();
    auto p = TomographyEngine::scanImage(m_solutionSteps[m_currentStepIndex]);

    m_currentStepIndex = (m_currentStepIndex + 1) % m_solutionSteps.size();
    m_gridWidget->setGrid(m_solutionSteps[m_currentStepIndex], p);
    
    appendLog(QString("Step %1 / %2").arg(m_currentStepIndex).arg(m_solutionSteps.size()), false);
}

void MainWindow::onClearGrid() {
    m_gridWidget->clear();
    m_scanInfoWidget->setVisible(false);
    m_solutionSteps.clear();
    m_btnNextStep->setEnabled(false);
}

void MainWindow::onRunBenchmark() {
    // Ensure we use the correct spin box instance
    int    size    = m_gridSizeSpin->value();
    double density = m_densitySlider->value() / 100.0;

    m_btnRun->setEnabled(false);
    m_progressBar->setValue(0);
    appendLog(QString("Starting 1,000-test benchmark — %1×%1 @ density %2")
                  .arg(size).arg(density, 0, 'f', 2), true);
    QApplication::processEvents();

    const int totalTests = 1000;
    long long tt1=0, tt2=0, tt3=0;
    long      tb1=0, tb2=0, tb3=0;
    int       s1=0,  s2=0,  s3=0;

    for (int i = 0; i < totalTests; ++i) {
        auto grid = TomographyEngine::generateRandomGrid(size, density);
        auto p    = TomographyEngine::scanImage(grid);

        BenchmarkResult r1 = m_engine.solveBlind(p);
        BenchmarkResult r2 = m_engine.solveHighProb(p);
        BenchmarkResult r3 = m_engine.solveLowProb(p);

        tt1 += r1.time_us; tb1 += r1.backtracks; if (r1.solved) s1++;
        tt2 += r2.time_us; tb2 += r2.backtracks; if (r2.solved) s2++;
        tt3 += r3.time_us; tb3 += r3.backtracks; if (r3.solved) s3++;

        if (i % 50 == 0) {
            m_progressBar->setValue(i);
            QApplication::processEvents();
        }
    }

    m_progressBar->setValue(1000);
    updateResultsTable(tt1/totalTests, tt2/totalTests, tt3/totalTests,
                       tb1/totalTests, tb2/totalTests, tb3/totalTests,
                       s1, s2, s3);

    // Stat cards
    int avgTime = (tt1/totalTests + tt2/totalTests + tt3/totalTests) / 3;
    int avgBack = (tb1/totalTests + tb2/totalTests + tb3/totalTests) / 3;
    double succPct = (s1 + s2 + s3) * 100.0 / (totalTests * 3);
    
    m_statTime->setTextFormat(Qt::RichText);
    m_statSucc->setTextFormat(Qt::RichText);

    m_statTime->setText(
        QString("%1 <span style='color:%2;font-size:11px;'>μs</span>")
            .arg(avgTime).arg(Pal::Dim));
    m_statBack->setText(QString::number(avgBack));
    m_statSucc->setText(
        QString("%1 <span style='color:%2;font-size:11px;'>%</span>")
            .arg(succPct, 0, 'f', 1).arg(Pal::Dim));

    const QString algoNames[3] = {"1 (Blind D&C)", "2 (High Prob)", "3 (Low Prob)"};
    int bestSucc = std::max({s1, s2, s3});
    QString bestAlgo = (s1==bestSucc) ? algoNames[0] : (s2==bestSucc) ? algoNames[1] : algoNames[2];
    appendLog(QString("Benchmark complete — best success rate: algo %1").arg(bestAlgo), true);

    m_btnRun->setEnabled(true);
}

void MainWindow::appendLog(const QString &msg, bool isSys) {
    QString ts = QDateTime::currentDateTime().toString("mm:ss");
    QString tagBg  = isSys ? "rgba(245,158,11,0.15)" : "rgba(20,184,166,0.15)";
    QString tagCol = isSys ? Pal::Amber : Pal::Teal;
    QString tagTxt = isSys ? "SYS" : "OK";

    m_logBox->append(
        QString("<span style='font-family:Courier New;font-size:11px;color:%5;'>"
                "<span style='color:%1;'>%2</span>&nbsp;"
                "<span style='background:%3;color:%4;padding:1px 5px;border-radius:1px;'>%6</span>"
                "&nbsp;%7</span>")
            .arg(Pal::Muted).arg(ts).arg(tagBg).arg(tagCol)
            .arg(Pal::TextBody).arg(tagTxt).arg(msg));

    m_logBox->verticalScrollBar()->setValue(m_logBox->verticalScrollBar()->maximum());
}

void MainWindow::updateResultsTable(int t1, int t2, int t3, int b1, int b2, int b3, int s1, int s2, int s3) {
    auto setCell = [&](int row, int col, const QString &text, const QString &color) {
        auto *item = m_resultsTable->item(row, col);
        item->setText(text);
        item->setForeground(QColor(color));
    };

    setCell(0, 1, QString::number(t1), Pal::Amber);
    setCell(1, 1, QString::number(t2), Pal::Amber);
    setCell(2, 1, QString::number(t3), Pal::Amber);

    setCell(0, 2, QString::number(b1), Pal::TextBright);
    setCell(1, 2, QString::number(b2), Pal::TextBright);
    setCell(2, 2, QString::number(b3), Pal::TextBright);

    int best = std::max({s1, s2, s3});
    setCell(0, 3, QString("%1/1000").arg(s1), s1==best ? Pal::Green : Pal::TextBright);
    setCell(1, 3, QString("%1/1000").arg(s2), s2==best ? Pal::Green : Pal::TextBright);
    setCell(2, 3, QString("%1/1000").arg(s3), s3==best ? Pal::Green : Pal::TextBright);
}