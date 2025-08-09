

#include "DTCParser.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

std::vector<DTCInfo> DTCParser::parseDTCResponse(const std::vector<uint8_t>& response, const std::string& ecu, const std::string& jsonFilePath) {
    std::vector<DTCInfo> dtcList;
    if (response.size() < 4 || response[0] != 0x59) return dtcList;
    int count = (response[1] << 8) | response[2];
    int offset = 3;
    QFile file(QString::fromStdString(jsonFilePath));
    QJsonDocument doc;
    if (file.open(QIODevice::ReadOnly)) {
        doc = QJsonDocument::fromJson(file.readAll());
        file.close();
    }
    QJsonObject root = doc.object();
    QJsonArray dtcArray = root["dtcList"].toArray();
    for (int i = 0; i < count; ++i) {
        QString code = QByteArray::fromRawData(reinterpret_cast<const char*>(&response[offset]), 3).toHex().toUpper();
        std::string description = "";
        std::string severity = "";
        for (const QJsonValue &val : dtcArray) {
            QJsonObject obj = val.toObject();
            if (obj["dtcCode"].toString().compare(code, Qt::CaseInsensitive) == 0) {
                description = obj["description"].toString().toStdString();
                severity = obj["severity"].toString().toStdString();
                break;
            }
        }
        DTCInfo info{ecu, code.toStdString(), description, severity};
        dtcList.push_back(info);
        offset += 3;
    }
    return dtcList;
}
