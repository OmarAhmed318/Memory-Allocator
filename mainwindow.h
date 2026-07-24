#pragma once

#include <QMainWindow>
#include <QTableWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QScrollArea>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QSplitter>
#include <QListWidget>

#include "memory_manager.h"


class MemoryMapWidget : public QWidget {
    Q_OBJECT
public:
    explicit MemoryMapWidget(QWidget* parent = nullptr);
    static QColor processColor(int index);

    void setData(const MemoryManager* mm);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    const MemoryManager* m_mm = nullptr;
};

// ── MainWindow ────────────────────────────────────────────────────────────
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onAllocate();

    void onDeallocate();

    void onSegmentCountChanged(int count);

private:
    MemoryManager m_mm;
    bool          m_initialized = false;

    QSpinBox*   m_totalMemSpin;
    QSpinBox*   m_numHolesSpin;
    QPushButton* m_setupBtn;
    QWidget*    m_holesInputArea;
    QVBoxLayout* m_holesLayout;

    // ── Allocation panel ──
    QComboBox*  m_methodCombo;
    QLineEdit*  m_pidEdit;
    QSpinBox*   m_segCountSpin;
    QWidget*    m_segInputArea;
    QVBoxLayout* m_segLayout;
    QPushButton* m_allocBtn;

    // ── Deallocation panel ──
    QListWidget* m_processList;
    QPushButton* m_deallocBtn;

    // ── Display area ──
    MemoryMapWidget* m_memMap;
    QTableWidget*    m_allocTable;
    QTableWidget*    m_holesTable;
    QTableWidget*    m_segTable;
    QLabel*          m_statusLabel;

    // ── Helpers ──
    void buildUI();
    void buildSetupPanel(QVBoxLayout* parent);
    void buildAllocationPanel(QVBoxLayout* parent);
    void buildDeallocationPanel(QVBoxLayout* parent);
    void buildDisplayArea(QSplitter* splitter);

    void refreshAll();
    void refreshMemoryMap();
    void refreshAllocTable();
    void refreshHolesTable();
    void refreshSegTable(const QString& pid);
    void refreshProcessList();

    void setStatus(const QString& msg, bool isError = false);
    void rebuildHoleInputs(int count);
    void rebuildSegInputs(int count);

    // Collect hole inputs from dynamic widgets
    std::vector<Hole> collectHoles();

    // Collect segment inputs from dynamic widgets
    std::vector<Segment> collectSegments();

    // Map pid → colour index for consistent colouring across widgets
    int pidColorIndex(const std::string& pid) const;
    mutable std::vector<std::string> m_pidOrder;   // insertion order
};