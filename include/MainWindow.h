#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QPushButton>
#include <QTextEdit>
#include <QTableWidget>
#include <QLabel>
#include <QProgressBar>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QComboBox>
#include <QWidget>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <vector>

#include "TomographyEngine.h"

namespace Pal {
const char Surface[] = "#0f111a";
const char Panel[] = "#13161f";
const char Card[] = "#1a1e26";
const char Border[] = "#2a2f3a";
const char Border2[] = "#3a3f4a";
const char TextBody[] = "#a6adba";
const char TextBright[] = "#cdd6f4";
const char Dim[] = "#5c6479";
const char Muted[] = "#454b59";
const char Amber[] = "#f59e0b";
const char AmberDim[] = "rgba(245,158,11,0.15)";
const char Teal[] = "#14b8a6";
const char Green[] = "#22c55e";
const char Blue[] = "#3b82f6";
const char Pink[] = "#ec4899";
const char Red[] = "#ef4444";
const char Ink[] = "#090a0f";
}

class GridWidget : public QWidget {
    Q_OBJECT
public:
    explicit GridWidget(QWidget *parent = nullptr);
    void setGrid(const std::vector<std::vector<int>> &grid, const Projections &proj);
    void clear();
protected:
    void paintEvent(QPaintEvent *) override;
private:
    std::vector<std::vector<int>> m_grid;
    Projections m_proj;
    bool m_hasData = false;
};

class PaneHeader : public QWidget {
    Q_OBJECT
public:
    explicit PaneHeader(const QString &tag, const QString &title, QWidget *parent = nullptr);
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onDensityChanged(int value);
    void onGenerateGrid();
    void onClearGrid();
    void onRunBenchmark();
    void onVisualizeAlgo();
    void onNextStep();

private:
    void setupUi();
    void setupStyles();
    void appendLog(const QString &msg, bool isSys);
    void updateResultsTable(int t1, int t2, int t3, int b1, int b2, int b3, int s1, int s2, int s3);

    QWidget* buildLeftPane();
    QWidget* buildRightPane();

    // Left pane widgets
    QSpinBox *m_gridSizeSpin;
    QSlider *m_densitySlider;
    QLabel *m_densityValLabel;
    GridWidget *m_gridWidget;
    QWidget *m_scanInfoWidget;
    QLabel *m_scanRowLabel;
    QLabel *m_scanColLabel;
    QLabel *m_scanDensLabel;
    QPushButton *m_btnGenerate;
    QPushButton *m_btnClear;
    QPushButton *m_btnVisualize;
    QComboBox *m_algoCombo; // Added to select algorithm

    // Right pane widgets
    QTableWidget *m_resultsTable;
    QProgressBar *m_progressBar;
    QPushButton *m_btnRun;
    QTextEdit *m_logBox;
    QLabel *m_statTime;
    QLabel *m_statBack;
    QLabel *m_statSucc;

    QPushButton *m_btnNextStep;
    std::vector<std::vector<std::vector<int>>> m_solutionSteps;
    int m_currentStepIndex = 0;

    TomographyEngine m_engine;
};

#endif // MAINWINDOW_H