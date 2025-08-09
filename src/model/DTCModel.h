#pragma once
#include <QString>

class DTCModel {
public:
    DTCModel(const QString &ecu, const QString &dtcCode, const QString &description, const QString &severity);

    QString ecu() const;
    QString dtcCode() const;
    QString description() const;
    QString severity() const;

    // Parse DTC from JSON
    static DTCModel fromJson(const QString &ecu, const QString &dtcCode, const QString &jsonFilePath);

private:
    QString m_ecu;
    QString m_dtcCode;
    QString m_description;
    QString m_severity;
};