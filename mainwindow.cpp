#include "mainwindow.h"

#include <QPainter>
#include <QPaintEvent>
#include <QMessageBox>
#include <QHeaderView>
#include <QFrame>
#include <QScrollBar>
#include <QFont>
#include <QFontDatabase>
#include <QDialog>
#include <QDialogButtonBox>

// ============================================================
//  MemoryMapWidget — custom painted memory bar
// ============================================================

MemoryMapWidget::MemoryMapWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumHeight(80);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void MemoryMapWidget::setData(const MemoryManager* mm) {
    m_mm = mm;
    update();   // Trigger paintEvent
}

// Build colour palette: 20 distinct, pleasant colours
QColor MemoryMapWidget::processColor(int index) {
    static const QColor palette[] = {
        {52,  152, 219},   // blue
        {231, 76,  60 },   // red
        {46,  204, 113},   // green
        {155, 89,  182},   // purple
        {230, 126, 34 },   // orange
        {26,  188, 156},   // teal
        {241, 196, 15 },   // yellow
        {52,  73,  94 },   // dark blue-grey
        {211, 84,  0  },   // dark orange
        {39,  174, 96 },   // dark green
        {142, 68,  173},   // dark purple
        {44,  62,  80 },   // navy
        {127, 140, 141},   // grey
        {243, 156, 18 },   // amber
        {22,  160, 133},   // dark teal
        {192, 57,  43 },   // dark red
        {41,  128, 185},   // steel blue
        {39,  174, 96 },   // emerald
        {243, 156, 18 },   // sunflower
        {149, 165, 166},   // concrete
    };
    return palette[index % 20];
}

void MemoryMapWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const int W = width();
    const int H = height();
    const int BAR_TOP    = 20;
    const int BAR_BOTTOM = H - 20;
    const int BAR_H      = BAR_BOTTOM - BAR_TOP;

    // Background
    painter.fillRect(rect(), QColor(30, 30, 46));

    if (!m_mm || m_mm->totalMemory == 0) {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, "Memory not initialised");
        return;
    }

    // Build a sorted region list (allocated + holes)
    struct Region {
        int         start, size;
        bool        isFree;
        std::string pid, segName;
    };
    std::vector<Region> regions;

    for (auto& e : m_mm->allocated)
        regions.push_back({e.start, e.size, false, e.pid, e.segName});
    for (auto& h : m_mm->holes)
        regions.push_back({h.start, h.size, true, "", ""});

    std::sort(regions.begin(), regions.end(),
              [](const Region& a, const Region& b){ return a.start < b.start; });

    // Build pid→colour index map
    std::vector<std::string> pidOrder;
    for (auto& r : regions)
        if (!r.isFree &&
            std::find(pidOrder.begin(), pidOrder.end(), r.pid) == pidOrder.end())
            pidOrder.push_back(r.pid);

    // Draw each region as a proportional rectangle
    for (auto& r : regions) {
        double ratio = static_cast<double>(r.size) / m_mm->totalMemory;
        int    rw    = std::max(2, static_cast<int>(ratio * W));
        int    rx    = static_cast<int>(
            static_cast<double>(r.start) / m_mm->totalMemory * W);

        QColor fill;
        if (r.isFree) {
            fill = QColor(60, 60, 80);   // dark grey for free
        } else {
            auto it = std::find(pidOrder.begin(), pidOrder.end(), r.pid);
            int idx = (it != pidOrder.end())
                          ? static_cast<int>(std::distance(pidOrder.begin(), it))
                          : 0;
            fill = processColor(idx);
        }

        QRect rect(rx, BAR_TOP, rw - 1, BAR_H);
        painter.fillRect(rect, fill);

        // Thin border
        painter.setPen(QColor(20, 20, 30));
        painter.drawRect(rect);

        // Label (show if wide enough)
        if (rw > 40) {
            painter.setPen(Qt::white);
            QFont f = painter.font();
            f.setPointSize(8);
            painter.setFont(f);
            QString lbl = r.isFree
                              ? QString("FREE\n%1").arg(r.size)
                              : QString("%1\n%2\n%3")
                                    .arg(QString::fromStdString(r.pid))
                                    .arg(QString::fromStdString(r.segName))
                                    .arg(r.size);
            painter.drawText(rect, Qt::AlignCenter, lbl);
        }

        // Address tick marks
        painter.setPen(QColor(180, 180, 180));
        QFont tf = painter.font();
        tf.setPointSize(7);
        painter.setFont(tf);
        painter.drawText(rx, BAR_TOP - 4,
                         QString::number(r.start));
    }

    // Draw total memory end address
    painter.setPen(QColor(180, 180, 180));
    painter.drawText(W - 30, BAR_TOP - 4,
                     QString::number(m_mm->totalMemory));
}

// ============================================================
//  MainWindow — builds the full window
// ============================================================

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Memory Allocator Simulator");
    setMinimumSize(1100, 700);
    buildUI();
}

// ── Build the entire window layout ───────────────────────────────────────
void MainWindow::buildUI() {
    // Central widget + top-level horizontal split:
    //   Left panel (controls) | Right panel (visualisation)
    auto* central  = new QWidget(this);
    auto* topLayout = new QHBoxLayout(central);
    topLayout->setSpacing(8);
    setCentralWidget(central);

    // ── Left panel (fixed width) ──
    auto* leftPanel  = new QWidget;
    auto* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setSpacing(6);
    leftPanel->setFixedWidth(360);

    buildSetupPanel(leftLayout);
    buildAllocationPanel(leftLayout);
    buildDeallocationPanel(leftLayout);
    leftLayout->addStretch();

    // ── Right panel (splitter: map on top, tables below) ──
    auto* splitter = new QSplitter(Qt::Vertical);
    buildDisplayArea(splitter);

    topLayout->addWidget(leftPanel);
    topLayout->addWidget(splitter, 1);
}

// ── Setup panel: total memory + holes ────────────────────────────────────
void MainWindow::buildSetupPanel(QVBoxLayout* parent) {
    auto* box    = new QGroupBox("1 · Initialise Memory");
    auto* layout = new QVBoxLayout(box);

    // Total memory row
    auto* row1 = new QHBoxLayout;
    row1->addWidget(new QLabel("Total Memory Size:"));
    m_totalMemSpin = new QSpinBox;
    m_totalMemSpin->setRange(1, 1000000);
    m_totalMemSpin->setValue(1024);
    row1->addWidget(m_totalMemSpin);
    layout->addLayout(row1);

    // Number of holes row
    auto* row2 = new QHBoxLayout;
    row2->addWidget(new QLabel("Number of Initial Holes:"));
    m_numHolesSpin = new QSpinBox;
    m_numHolesSpin->setRange(0, 20);
    m_numHolesSpin->setValue(2);
    row2->addWidget(m_numHolesSpin);
    layout->addLayout(row2);

    // Dynamic holes input area (scrollable)
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFixedHeight(130);
    auto* holesContainer = new QWidget;
    m_holesLayout = new QVBoxLayout(holesContainer);
    m_holesLayout->setSpacing(4);
    scroll->setWidget(holesContainer);
    m_holesInputArea = holesContainer;
    layout->addWidget(scroll);

    // Rebuild hole inputs when count changes
    connect(m_numHolesSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::rebuildHoleInputs);

    // Initialise button
    m_setupBtn = new QPushButton("Initialise Memory");
    m_setupBtn->setStyleSheet("background:#2980b9;color:white;padding:6px;border-radius:4px;");
    layout->addWidget(m_setupBtn);

    connect(m_setupBtn, &QPushButton::clicked, this, [this]() {
        int total = m_totalMemSpin->value();
        auto holes = collectHoles();

        // Edge case: validate holes don't exceed total
        for (auto& h : holes) {
            if (h.start + h.size > total) {
                setStatus("Hole at @" + QString::number(h.start) +
                              " exceeds total memory. Clamped.", true);
                h.size = total - h.start;
            }
            if (h.start < 0 || h.size <= 0) {
                setStatus("Invalid hole parameters.", true);
                return;
            }
        }

        m_mm = MemoryManager(total, holes);
        m_pidOrder.clear();
        m_initialized = true;
        refreshAll();
        setStatus("Memory initialised. Total: " + QString::number(total) + " units.");
    });

    parent->addWidget(box);

    // Build initial hole inputs
    rebuildHoleInputs(m_numHolesSpin->value());
}

// ── Allocation panel ──────────────────────────────────────────────────────
void MainWindow::buildAllocationPanel(QVBoxLayout* parent) {
    auto* box    = new QGroupBox("2 · Allocate Process");
    auto* layout = new QVBoxLayout(box);

    // Method selector
    auto* row1 = new QHBoxLayout;
    row1->addWidget(new QLabel("Method:"));
    m_methodCombo = new QComboBox;
    m_methodCombo->addItem("First-Fit", "first");
    m_methodCombo->addItem("Best-Fit",  "best");
    row1->addWidget(m_methodCombo);
    layout->addLayout(row1);

    // PID input
    auto* row2 = new QHBoxLayout;
    row2->addWidget(new QLabel("Process ID:"));
    m_pidEdit = new QLineEdit;
    m_pidEdit->setPlaceholderText("e.g. P1");
    row2->addWidget(m_pidEdit);
    layout->addLayout(row2);

    // Segment count
    auto* row3 = new QHBoxLayout;
    row3->addWidget(new QLabel("Segments:"));
    m_segCountSpin = new QSpinBox;
    m_segCountSpin->setRange(1, 10);
    m_segCountSpin->setValue(2);
    row3->addWidget(m_segCountSpin);
    layout->addLayout(row3);

    // Dynamic segment input area (scrollable)
    auto* scroll2 = new QScrollArea;
    scroll2->setWidgetResizable(true);
    scroll2->setFixedHeight(140);
    auto* segContainer = new QWidget;
    m_segLayout = new QVBoxLayout(segContainer);
    m_segLayout->setSpacing(4);
    scroll2->setWidget(segContainer);
    m_segInputArea = segContainer;
    layout->addWidget(scroll2);

    connect(m_segCountSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &MainWindow::onSegmentCountChanged);

    // Allocate button
    m_allocBtn = new QPushButton("Allocate Process");
    m_allocBtn->setStyleSheet("background:#27ae60;color:white;padding:6px;border-radius:4px;");
    layout->addWidget(m_allocBtn);
    connect(m_allocBtn, &QPushButton::clicked, this, &MainWindow::onAllocate);

    parent->addWidget(box);

    // Build initial segment inputs
    rebuildSegInputs(m_segCountSpin->value());
}

// ── Deallocation panel ────────────────────────────────────────────────────
void MainWindow::buildDeallocationPanel(QVBoxLayout* parent) {
    auto* box    = new QGroupBox("3 · Deallocate Process");
    auto* layout = new QVBoxLayout(box);

    layout->addWidget(new QLabel("Active Processes:"));

    // List of currently allocated pids (click to select)
    m_processList = new QListWidget;
    m_processList->setFixedHeight(80);
    layout->addWidget(m_processList);

    m_deallocBtn = new QPushButton("Deallocate Selected");
    m_deallocBtn->setStyleSheet("background:#c0392b;color:white;padding:6px;border-radius:4px;");
    layout->addWidget(m_deallocBtn);
    connect(m_deallocBtn, &QPushButton::clicked, this, &MainWindow::onDeallocate);

    // Status label
    m_statusLabel = new QLabel;
    m_statusLabel->setWordWrap(true);
    m_statusLabel->setStyleSheet("padding:4px;border-radius:3px;");
    layout->addWidget(m_statusLabel);

    parent->addWidget(box);
}

// ── Right display area: memory bar + tables ───────────────────────────────
void MainWindow::buildDisplayArea(QSplitter* splitter) {
    // ── Top: memory bar ──
    auto* mapBox    = new QGroupBox("Memory Map");
    auto* mapLayout = new QVBoxLayout(mapBox);
    m_memMap = new MemoryMapWidget;
    mapLayout->addWidget(m_memMap);
    splitter->addWidget(mapBox);

    // ── Bottom: three tables side by side ──
    auto* tablesWidget = new QWidget;
    auto* tablesLayout = new QHBoxLayout(tablesWidget);

    // Allocated partitions table
    auto* allocBox    = new QGroupBox("Allocated Partitions");
    auto* allocLayout = new QVBoxLayout(allocBox);
    m_allocTable = new QTableWidget(0, 5);
    m_allocTable->setHorizontalHeaderLabels({"PID","Segment","Start","End","Size"});
    m_allocTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_allocTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_allocTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    allocLayout->addWidget(m_allocTable);
    tablesLayout->addWidget(allocBox);

    // Holes table
    auto* holesBox    = new QGroupBox("Free Holes");
    auto* holesLayout = new QVBoxLayout(holesBox);
    m_holesTable = new QTableWidget(0, 3);
    m_holesTable->setHorizontalHeaderLabels({"Start","End","Size"});
    m_holesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_holesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    holesLayout->addWidget(m_holesTable);
    tablesLayout->addWidget(holesBox);

    // Segment table
    auto* segBox    = new QGroupBox("Segment Table (last allocated)");
    auto* segLayout2 = new QVBoxLayout(segBox);
    m_segTable = new QTableWidget(0, 4);
    m_segTable->setHorizontalHeaderLabels({"Segment","Base","Limit","Size"});
    m_segTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_segTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    segLayout2->addWidget(m_segTable);
    tablesLayout->addWidget(segBox);

    splitter->addWidget(tablesWidget);
    splitter->setSizes({200, 400});
}

// ============================================================
//  Slots
// ============================================================

// ── Allocate button clicked ───────────────────────────────────────────────
void MainWindow::onAllocate() {
    if (!m_initialized) {
        setStatus("Please initialise memory first.", true); return;
    }

    QString pid = m_pidEdit->text().trimmed();
    if (pid.isEmpty()) {
        setStatus("Process ID cannot be empty.", true); return;
    }

    // Edge case: duplicate pid
    if (m_mm.isAllocated(pid.toStdString())) {
        setStatus("Process " + pid + " is already in memory.", true); return;
    }

    // Edge case: no free holes
    if (m_mm.holes.empty()) {
        setStatus("No free holes available.", true); return;
    }

    // Build Process from UI inputs
    Process proc;
    proc.pid = pid.toStdString();
    proc.segments = collectSegments();

    if (proc.segments.empty()) {
        setStatus("No valid segments entered.", true); return;
    }

    std::string method = m_methodCombo->currentData().toString().toStdString();

    // Delegate to MemoryManager (no UI logic there)
    auto result = m_mm.allocate(proc, method);

    if (!result.success) {
        setStatus(QString::fromStdString(result.errorMessage), true);
        return;
    }

    // Track pid for colour consistency
    if (std::find(m_pidOrder.begin(), m_pidOrder.end(), proc.pid) == m_pidOrder.end())
        m_pidOrder.push_back(proc.pid);

    setStatus("Process " + pid + " allocated successfully.");
    refreshAll();
    refreshSegTable(pid);   // Show segment table for the just-allocated process
}

// ── Deallocate button clicked ─────────────────────────────────────────────
void MainWindow::onDeallocate() {
    if (!m_initialized) {
        setStatus("Please initialise memory first.", true); return;
    }

    auto* item = m_processList->currentItem();
    if (!item) {
        setStatus("Please select a process to deallocate.", true); return;
    }

    QString pid = item->text();
    bool ok = m_mm.deallocate(pid.toStdString());
    if (!ok) {
        setStatus("Process " + pid + " not found.", true); return;
    }

    setStatus("Process " + pid + " deallocated. Adjacent holes merged.");
    refreshAll();
}

// ── Segment count spin changed ────────────────────────────────────────────
void MainWindow::onSegmentCountChanged(int count) {
    rebuildSegInputs(count);
}

// ============================================================
//  Refresh helpers
// ============================================================

void MainWindow::refreshAll() {
    refreshMemoryMap();
    refreshAllocTable();
    refreshHolesTable();
    refreshProcessList();
}

void MainWindow::refreshMemoryMap() {
    m_memMap->setData(m_initialized ? &m_mm : nullptr);
}

void MainWindow::refreshAllocTable() {
    m_allocTable->setRowCount(0);
    for (auto& e : m_mm.allocated) {
        int row = m_allocTable->rowCount();
        m_allocTable->insertRow(row);

        // Colour-code each row by pid
        int   ci    = pidColorIndex(e.pid);
        QColor bg   = MemoryMapWidget::processColor(ci);
        QColor fg   = Qt::white;

        auto addCell = [&](int col, const QString& text) {
            auto* cell = new QTableWidgetItem(text);
            cell->setBackground(bg);
            cell->setForeground(fg);
            m_allocTable->setItem(row, col, cell);
        };

        addCell(0, QString::fromStdString(e.pid));
        addCell(1, QString::fromStdString(e.segName));
        addCell(2, QString::number(e.start));
        addCell(3, QString::number(e.start + e.size - 1));
        addCell(4, QString::number(e.size));
    }
}

void MainWindow::refreshHolesTable() {
    m_holesTable->setRowCount(0);
    for (auto& h : m_mm.holes) {
        int row = m_holesTable->rowCount();
        m_holesTable->insertRow(row);
        m_holesTable->setItem(row, 0, new QTableWidgetItem(QString::number(h.start)));
        m_holesTable->setItem(row, 1, new QTableWidgetItem(QString::number(h.start + h.size - 1)));
        m_holesTable->setItem(row, 2, new QTableWidgetItem(QString::number(h.size)));
    }
}

void MainWindow::refreshSegTable(const QString& pid) {
    m_segTable->setRowCount(0);
    m_segTable->parentWidget()->setWindowTitle(
        "Segment Table – " + pid);

    int ci    = pidColorIndex(pid.toStdString());
    QColor bg = MemoryMapWidget::processColor(ci);

    for (auto& e : m_mm.allocated) {
        if (e.pid != pid.toStdString()) continue;
        int row = m_segTable->rowCount();
        m_segTable->insertRow(row);

        auto addCell = [&](int col, const QString& text) {
            auto* cell = new QTableWidgetItem(text);
            cell->setBackground(bg);
            cell->setForeground(Qt::white);
            m_segTable->setItem(row, col, cell);
        };
        addCell(0, QString::fromStdString(e.segName));
        addCell(1, QString::number(e.start));
        addCell(2, QString::number(e.start + e.size - 1));
        addCell(3, QString::number(e.size));
    }
}

void MainWindow::refreshProcessList() {
    m_processList->clear();
    for (auto& pid : m_mm.activeProcesses())
        m_processList->addItem(QString::fromStdString(pid));
}

// ── Status bar helper ─────────────────────────────────────────────────────
void MainWindow::setStatus(const QString& msg, bool isError) {
    m_statusLabel->setText(msg);
    m_statusLabel->setStyleSheet(
        isError
            ? "background:#fadbd8;color:#c0392b;padding:4px;border-radius:3px;"
            : "background:#d5f5e3;color:#1e8449;padding:4px;border-radius:3px;");
}

// ── Dynamically build hole input rows ────────────────────────────────────
void MainWindow::rebuildHoleInputs(int count) {
    // Remove all existing child widgets from layout
    QLayoutItem* child;
    while ((child = m_holesLayout->takeAt(0)) != nullptr) {
        if (child->widget()) child->widget()->deleteLater();
        delete child;
    }

    for (int i = 0; i < count; ++i) {
        auto* row    = new QHBoxLayout;
        auto* lbl    = new QLabel(QString("Hole %1:").arg(i + 1));
        lbl->setFixedWidth(52);

        auto* startSpin = new QSpinBox;
        startSpin->setRange(0, 1000000);
        startSpin->setPrefix("@");
        startSpin->setObjectName(QString("holeStart_%1").arg(i));

        auto* sizeSpin = new QSpinBox;
        sizeSpin->setRange(1, 1000000);
        sizeSpin->setPrefix("sz:");
        sizeSpin->setObjectName(QString("holeSize_%1").arg(i));

        row->addWidget(lbl);
        row->addWidget(startSpin);
        row->addWidget(sizeSpin);

        auto* rowWidget = new QWidget;
        rowWidget->setLayout(row);
        m_holesLayout->addWidget(rowWidget);
    }
    m_holesLayout->addStretch();
}

// ── Dynamically build segment input rows ─────────────────────────────────
void MainWindow::rebuildSegInputs(int count) {
    QLayoutItem* child;
    while ((child = m_segLayout->takeAt(0)) != nullptr) {
        if (child->widget()) child->widget()->deleteLater();
        delete child;
    }

    for (int i = 0; i < count; ++i) {
        auto* row  = new QHBoxLayout;
        auto* lbl  = new QLabel(QString("Seg %1:").arg(i + 1));
        lbl->setFixedWidth(44);

        auto* nameEdit = new QLineEdit;
        nameEdit->setPlaceholderText("Name");
        nameEdit->setObjectName(QString("segName_%1").arg(i));
        nameEdit->setFixedWidth(80);

        auto* sizeSpin = new QSpinBox;
        sizeSpin->setRange(1, 1000000);
        sizeSpin->setPrefix("sz:");
        sizeSpin->setObjectName(QString("segSize_%1").arg(i));

        row->addWidget(lbl);
        row->addWidget(nameEdit);
        row->addWidget(sizeSpin);

        auto* rowWidget = new QWidget;
        rowWidget->setLayout(row);
        m_segLayout->addWidget(rowWidget);
    }
    m_segLayout->addStretch();
}

// ── Collect hole values from dynamic widgets ──────────────────────────────
std::vector<Hole> MainWindow::collectHoles() {
    std::vector<Hole> holes;
    int count = m_numHolesSpin->value();
    for (int i = 0; i < count; ++i) {
        auto* startSpin = m_holesInputArea->findChild<QSpinBox*>(
            QString("holeStart_%1").arg(i));
        auto* sizeSpin  = m_holesInputArea->findChild<QSpinBox*>(
            QString("holeSize_%1").arg(i));
        if (startSpin && sizeSpin)
            holes.push_back({startSpin->value(), sizeSpin->value()});
    }
    return holes;
}

// ── Collect segment values from dynamic widgets ───────────────────────────
std::vector<Segment> MainWindow::collectSegments() {
    std::vector<Segment> segs;
    int count = m_segCountSpin->value();
    for (int i = 0; i < count; ++i) {
        auto* nameEdit = m_segInputArea->findChild<QLineEdit*>(
            QString("segName_%1").arg(i));
        auto* sizeSpin = m_segInputArea->findChild<QSpinBox*>(
            QString("segSize_%1").arg(i));
        if (nameEdit && sizeSpin) {
            Segment s;
            s.name  = nameEdit->text().trimmed().isEmpty()
                         ? "Seg" + std::to_string(i + 1)
                         : nameEdit->text().toStdString();
            s.size  = sizeSpin->value();
            s.start = -1;
            segs.push_back(s);
        }
    }
    return segs;
}

// ── Map a pid to a stable colour index ───────────────────────────────────
int MainWindow::pidColorIndex(const std::string& pid) const {
    for (std::size_t i = 0; i < m_pidOrder.size(); ++i)
        if (m_pidOrder[i] == pid) return static_cast<int>(i);
    return 0;
}