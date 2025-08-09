
#pragma once
#include <QObject>
#include "../utils/DTCParser.h"

class DiagController : public QObject {
    Q_OBJECT
public:
    explicit DiagController(QObject *parent = nullptr);

    // Check Vector hardware status
    bool checkHardwareStatus(QWidget *parent);

    // Send and receive data via Vector API
    bool sendUDSRequest(const QString &ecu, const QByteArray &request, QByteArray &response);

    // Process ECU response, parse DTCs and return the list
    QList<DTCInfo> processDTCResponse(const QByteArray &response, const QString &ecu);

    // Request reading DTCs from selected ECUs
    void requestDTCs(const QStringList &selectedECUs);

    // Open and initialize Vector CAN channel (auto-select first CAN channel)
    bool connectHardware(QWidget* parent, uint32_t baudRate = 500000);

signals:
    void dtcReceived(const QList<DTCInfo> &dtcList);
};
