#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCheckBox>
#include <QToolButton>
#include <QMenu>
#include <QMap>
#include <QPushButton>
#include <QTableWidget>
#include <QAction>

#include "../model/DTCModel.h"
#include "../utils/DTCParser.h" // for DTCInfo

class DiagController; // forward declaration

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    // UI Elements
    QWidget* centralWidget;
    QCheckBox* selectAllCheckBox;
    QToolButton* ecuSelectButton;
    QMenu* ecuMenu;
    QMap<QString, QAction*> ecuActions;

    QPushButton* readButton;
    QPushButton* connectButton;
    QPushButton* exitButton;

    QTableWidget* dtcTable;

    // Controller
    DiagController* diagController;

    // Setup functions
    void setupUi();
    void setupConnections();

private slots:
    void handleReadDTCs();
    void handleConnect();
    void handleExit();
    void updateDtcTable(const QList<DTCInfo>& dtcList);
};

#endif // MAINWINDOW_H
