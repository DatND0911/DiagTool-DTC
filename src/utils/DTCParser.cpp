#include "DTCParser.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

std::vector<DTCInfo> DTCParser::parseDTCResponse(const std::vector<uint8_t>& response,
                                                 const std::string& ecu,
                                                 const std::string& jsonFilePath) {
    std::vector<DTCInfo> dtcList;
    if (response.size() < 5 || response[0] != 0x59 || response[1] != 0x02) {
        // Có thể xử lý 0x7F tại đây nếu muốn
        return dtcList;
    }

    // Tải JSON một lần (tùy chọn)
    QJsonArray dtcArray;
    if (!jsonFilePath.empty()) {
        QFile file(QString::fromStdString(jsonFilePath));
        if (file.open(QIODevice::ReadOnly)) {
            QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
            QJsonObject root = doc.object();
            dtcArray = root["dtcList"].toArray();
        }
    }

    size_t offset = 5; // bỏ qua 0x59, subfunc, availability, format, mask
    while (offset + 3 < response.size()) {
        uint32_t dtcCode = (uint32_t(response[offset]) << 16) |
                           (uint32_t(response[offset + 1]) << 8) |
                           uint32_t(response[offset + 2]);
        // uint8_t status = response[offset + 3];

        QString code = QString("%1").arg(dtcCode, 6, 16, QLatin1Char('0')).toUpper();
        std::string description;
        std::string severity;

        // Tra mô tả/mức độ nếu có JSON
        if (!dtcArray.isEmpty()) {
            for (const QJsonValue &val : dtcArray) {
                QJsonObject obj = val.toObject();
                if (obj["dtcCode"].toString().compare(code, Qt::CaseInsensitive) == 0) {
                    description = obj["description"].toString().toStdString();
                    severity = obj["severity"].toString().toStdString();
                    break;
                }
            }
        }

        dtcList.push_back(DTCInfo{ecu, code.toStdString(), description, severity});
        offset += 4;
    }
    return dtcList;
}