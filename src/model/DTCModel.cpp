#include "DTCModel.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QIODevice>
    
DTCModel::DTCModel(const QString &ecu, const QString &dtcCode, const QString &description, const QString &severity)
    : m_ecu(ecu), m_dtcCode(dtcCode), m_description(description), m_severity(severity) {}

QString DTCModel::ecu() const { return m_ecu; }
QString DTCModel::dtcCode() const { return m_dtcCode; }
QString DTCModel::description() const { return m_description; }
QString DTCModel::severity() const { return m_severity; }

DTCModel DTCModel::fromJson(const QString &ecu, const QString &dtcCode, const QString &jsonFilePath) {
    QString description;
    QString severity;
    QFile file(jsonFilePath);
    if (file.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        QJsonObject root = doc.object();
        QJsonArray dtcArray = root["dtcList"].toArray();
        for (const QJsonValue &val : dtcArray) {
            QJsonObject obj = val.toObject();
            if (obj["dtcCode"].toString().compare(dtcCode, Qt::CaseInsensitive) == 0) {
                description = obj["description"].toString();
                severity = obj["severity"].toString();
                break;
            }
        }
    }
    return DTCModel(ecu, dtcCode, description, severity);
}
