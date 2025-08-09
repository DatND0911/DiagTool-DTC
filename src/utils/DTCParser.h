
#pragma once
#include <QString>
#include <QList>
#include <QByteArray>

struct DTCInfo {
    std::string ecu;
    std::string dtcCode;
    std::string description;
    std::string severity;
};

class DTCParser {
public:
    static std::vector<DTCInfo> parseDTCResponse(const std::vector<uint8_t>& response, const std::string& ecu, const std::string& jsonFilePath);
};