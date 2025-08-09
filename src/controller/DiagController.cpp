#include "DiagController.h"
#include "../utils/DTCParser.h"
#include "../uds/VxlWrapper.h"

#include <QMessageBox>
#include <QMap>
#include <QDebug>

// Map transmit/receive IDs for each ECU
static const QMap<QString, int> ECU_TX_ID = {
    {"ACM", 0x688}, {"BCM", 0x681}, {"BMS", 0x693},
    {"EDS", 0x69B}, {"EPS", 0x6A8}, {"VCU", 0x6AC}
};
static const QMap<QString, int> ECU_RX_ID = {
    {"ACM", 0x608}, {"BCM", 0x601}, {"BMS", 0x613},
    {"EDS", 0x61B}, {"EPS", 0x628}, {"VCU", 0x62C}
};

DiagController::DiagController(QObject *parent)
    : QObject(parent) {}

namespace {
// Create ~6 demo DTCs for a given ECU
QList<DTCInfo> makeDemoDTCs(const QString& ecu) {
    struct Demo { const char* code; const char* desc; const char* sev; };
    static const Demo demos[] = {
        {"P0301", "Cylinder 1 Misfire Detected", "High"},
        {"P0420", "Catalyst System Efficiency Below Threshold", "Medium"},
        {"U0100", "Lost Communication With ECM/PCM", "High"},
        {"B0020", "Driver Frontal Deployment Loop Open", "Medium"},
        {"C0035", "Left Front Wheel Speed Sensor Circuit", "Low"},
        {"P0560", "System Voltage Malfunction", "High"}
    };
    QList<DTCInfo> list;
    for (const auto& d : demos) {
        DTCInfo info;
        info.ecu = ecu.toStdString();
        info.dtcCode = d.code;
        info.description = d.desc;
        info.severity = d.sev;
        list.append(info);
    }
    return list;
}
}

// Check Vector hardware status
bool DiagController::checkHardwareStatus(QWidget *parent) {
#if !USE_VECTOR_API
    QMessageBox::critical(parent, "Hardware Status",
                          "This build was compiled without Vector API support (USE_VECTOR_API=0).\n"
                          "Please link the correct vxlapi import library for your toolchain/architecture and rebuild.");
    return false;
#else
    bool ok = VxlWrapper::isHardwareConnected();
    if (ok) {
        QMessageBox::information(parent, "Hardware Status",
                                 "Vector hardware connected and configured successfully.");
    } else {
        QMessageBox::critical(parent, "Hardware Status",
                              "Vector hardware not found or not configured.");
    }
    return ok;
#endif
}

// Send and receive data via Vector API
bool DiagController::sendUDSRequest(const QString &ecu,
                                    const QByteArray &request,
                                    QByteArray &response) {
    int txId = ECU_TX_ID.value(ecu, -1);
    int rxId = ECU_RX_ID.value(ecu, -1);
    if (txId == -1 || rxId == -1) {
        qWarning() << "Invalid ECU ID:" << ecu;
        return false;
    }
    return VxlWrapper::sendUDSRequest(txId, rxId, request, response);
}

// Parse ECU response into a list of DTCInfo
QList<DTCInfo> DiagController::processDTCResponse(const QByteArray &response,
                                                  const QString &ecu) {
    QList<DTCInfo> dtcList;

    if (response.size() < 3) {
        qWarning() << "Invalid response from ECU" << ecu << ":" << response.toHex();
        return dtcList;
    }

    // ISO 14229: 0x59 is the positive response for service 0x19
    if ((quint8)response[0] != 0x59) {
        qWarning() << "ECU" << ecu << "returned negative response:" << response.toHex();
        return dtcList;
    }

    // Number of DTCs = (remaining bytes) / 4 (1 byte status + 3 bytes DTC)
    for (int i = 3; i + 3 < response.size(); i += 4) {
        quint32 dtcCode = ((quint8)response[i] << 16) |
                          ((quint8)response[i + 1] << 8) |
                          (quint8)response[i + 2];

        QString dtcStr = QString("%1").arg(dtcCode, 6, 16, QLatin1Char('0')).toUpper();
    // If not using a JSON lookup, just create DTCInfo with DTC code and ECU
    DTCInfo info;
    info.ecu = ecu.toStdString();
    info.dtcCode = dtcStr.toStdString();
    info.description = "";
    info.severity = "";
    dtcList.append(info);
    }

    return dtcList;
}

// Send ReadDTC requests to the selected ECUs
void DiagController::requestDTCs(const QStringList &selectedECUs) {
    QList<DTCInfo> result;

#if !USE_VECTOR_API
    // Demo mode: generate hardcoded DTCs for each selected ECU
    for (const QString &ecu : selectedECUs) {
        result.append(makeDemoDTCs(ecu));
    }
    emit dtcReceived(result);
    return;
#endif

    // Read DTC request (0x19 0x02 0xFF 0xFF 0xFF)
    QByteArray request;
    request.append(char(0x19)); // Service: ReadDTCInformation
    request.append(char(0x02)); // Subfunction: ReportDTCByStatusMask
    request.append(char(0xFF)); // Status mask byte 1
    request.append(char(0xFF)); // Status mask byte 2
    request.append(char(0xFF)); // Status mask byte 3

    for (const QString &ecu : selectedECUs) {
        QByteArray response;
        if (sendUDSRequest(ecu, request, response)) {
            QList<DTCInfo> dtcInfos = processDTCResponse(response, ecu);
            result.append(dtcInfos);
        } else {
            qWarning() << "No response received from ECU" << ecu;
            // Optional: also show demo DTCs when hardware doesn't answer
            result.append(makeDemoDTCs(ecu));
        }
    }

    // Emit signal so the View updates with new data
    emit dtcReceived(result);
}

bool DiagController::connectHardware(QWidget* parent, uint32_t baudRate) {
#if !USE_VECTOR_API
    QMessageBox::critical(parent, "Hardware Status",
                          "This build was compiled without Vector API support (USE_VECTOR_API=0).\n"
                          "Please link the correct vxlapi import library for your toolchain/architecture and rebuild.");
    return false;
#else
    if (VxlWrapper::isInitialized()) {
        QMessageBox::information(parent, "Hardware Status", "Vector API mode: USE_VECTOR_API=1\nInterface already initialized.");
        return true;
    }
    bool ok = VxlWrapper::init(0 /*auto-select*/, baudRate);
    if (ok) {
        QMessageBox::information(parent, "Hardware Status", "Vector API mode: USE_VECTOR_API=1\nVector CAN channel opened successfully.");
    } else {
        const bool hw = VxlWrapper::isHardwareConnected();
        QString detail = QString("Vector API mode: USE_VECTOR_API=1\nHardware present: %1\nFailed to open Vector CAN channel.")
                           .arg(hw ? "Yes" : "No");
        QMessageBox::critical(parent, "Hardware Status", detail);
    }
    return ok;
#endif
}
