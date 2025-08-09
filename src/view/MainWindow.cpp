#include "MainWindow.h"
#include "../model/DTCModel.h"
#include "../controller/DiagController.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QHeaderView>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), diagController(new DiagController(this))
{
    setupUi();
    setupConnections();
}

MainWindow::~MainWindow() {}

void MainWindow::setupUi() {
    centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    setWindowTitle("DTC Tool");

    QHBoxLayout* topLayout = new QHBoxLayout();

    selectAllCheckBox = new QCheckBox("All ECUs");

    ecuSelectButton = new QToolButton();
    ecuSelectButton->setText("Select ECUs");
    ecuSelectButton->setPopupMode(QToolButton::InstantPopup);

    ecuMenu = new QMenu(this);
    QStringList ecuList = { "ACM", "BCM", "BMS", "EPS", "VCU", "EDS" };
    for (const QString& ecu : ecuList) {
        QAction* action = new QAction(ecu, this);
        action->setCheckable(true);
        ecuMenu->addAction(action);
        ecuActions.insert(ecu, action);
    }
    ecuSelectButton->setMenu(ecuMenu);

    readButton = new QPushButton("Read DTCs");
    connectButton = new QPushButton("Connect");
    exitButton = new QPushButton("Exit");

    topLayout->addWidget(selectAllCheckBox);
    topLayout->addWidget(ecuSelectButton);
    topLayout->addWidget(readButton);
    topLayout->addWidget(connectButton);
    topLayout->addWidget(exitButton);

    dtcTable = new QTableWidget(this);
    dtcTable->setColumnCount(4);
    dtcTable->setHorizontalHeaderLabels({"ECU", "DTC Code", "Description", "Severity"});
    dtcTable->horizontalHeader()->setStretchLastSection(true);
    dtcTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    dtcTable->setSelectionBehavior(QAbstractItemView::SelectRows);

    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(dtcTable);
}

void MainWindow::setupConnections() {
    connect(selectAllCheckBox, &QCheckBox::toggled, this, [=](bool checked) {
        for (QAction* action : ecuActions.values()) {
            action->setChecked(checked);
            action->setEnabled(!checked);
        }
    });

    connect(readButton, &QPushButton::clicked, this, &MainWindow::handleReadDTCs);
    connect(connectButton, &QPushButton::clicked, this, &MainWindow::handleConnect);
    connect(exitButton, &QPushButton::clicked, this, &MainWindow::handleExit);

    connect(diagController, &DiagController::dtcReceived, this, &MainWindow::updateDtcTable);
}

void MainWindow::handleReadDTCs() {
    QStringList selectedEcus;
    if (selectAllCheckBox->isChecked()) {
        selectedEcus = ecuActions.keys();
    } else {
        for (const QString& ecu : ecuActions.keys()) {
            if (ecuActions[ecu]->isChecked()) {
                selectedEcus.append(ecu);
            }
        }
    }
    if (selectedEcus.isEmpty()) {
        QMessageBox::warning(this, "No ECUs Selected", "Please select at least one ECU.");
        return;
    }
    diagController->requestDTCs(selectedEcus);
}

void MainWindow::handleConnect() {
    // Try to open and initialize the Vector CAN interface at 500 kbit/s (matches your Virtual CAN default)
    if (!diagController->connectHardware(this, 500000)) {
        // fallback: show status to clarify build configuration
        diagController->checkHardwareStatus(this);
    }
}

void MainWindow::handleExit() {
    close();
}

void MainWindow::updateDtcTable(const QList<DTCInfo>& dtcList) {
    dtcTable->setRowCount(0);
    for (const auto& dtc : dtcList) {
        int row = dtcTable->rowCount();
        dtcTable->insertRow(row);
    dtcTable->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(dtc.ecu)));
    dtcTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(dtc.dtcCode)));
    dtcTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(dtc.description)));
    dtcTable->setItem(row, 3, new QTableWidgetItem(QString::fromStdString(dtc.severity)));
    }
}
