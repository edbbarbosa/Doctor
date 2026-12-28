#ifndef PATIENT_H
#define PATIENT_H

#include <QString>
#include <QStringList>
#include <QJsonArray>
#include <QJsonObject>
#include <QUuid>

struct Patient {
    QString id;
    QString name;
    QString address;
    QString telephone;
    QString zipCode;
    QString dob;
    QString description;
    QStringList attachedFiles;
    QString bloodType;
    QString photoPath;
    QString height;
    QString weight;
    QStringList drugs;

    QJsonObject toJson() const {
        QJsonObject obj;
        obj[QStringLiteral("id")] = id.trimmed().isEmpty()
                                        ? QUuid::createUuid().toString(QUuid::WithoutBraces)
                                        : id;
        obj[QStringLiteral("name")] = name;
        obj[QStringLiteral("address")] = address;
        obj[QStringLiteral("telephone")] = telephone;
        obj[QStringLiteral("zipCode")] = zipCode;
        obj[QStringLiteral("dob")] = dob;
        obj[QStringLiteral("description")] = description;
        obj[QStringLiteral("bloodType")] = bloodType;
        obj[QStringLiteral("photoPath")] = photoPath;
        obj[QStringLiteral("height")] = height;
        obj[QStringLiteral("weight")] = weight;

        QJsonArray filesArray;
        for (const QString &filePath : attachedFiles) {
            filesArray.append(filePath);
        }
        obj[QStringLiteral("attachedFiles")] = filesArray;

        QJsonArray drugsArray;
        for (const QString &drug : drugs) {
            if (!drug.trimmed().isEmpty())
                drugsArray.append(drug.trimmed());
        }
        obj[QStringLiteral("drugs")] = drugsArray;

        return obj;
    }

    static Patient fromJson(const QJsonObject &obj){
        Patient patient;
        patient.id = obj.value(QStringLiteral("id")).toString().trimmed();
        if (patient.id.isEmpty())
            patient.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        patient.name = obj.value(QStringLiteral("name")).toString();
        patient.address = obj.value(QStringLiteral("address")).toString();
        patient.telephone = obj.value(QStringLiteral("telephone")).toString();
        patient.zipCode = obj.value(QStringLiteral("zipCode")).toString();
        patient.dob = obj.value(QStringLiteral("dob")).toString();
        patient.description = obj.value(QStringLiteral("description")).toString();
        patient.bloodType = obj.value(QStringLiteral("bloodType")).toString();
        patient.photoPath = obj.value(QStringLiteral("photoPath")).toString();
        patient.height = obj.value(QStringLiteral("height")).toString();
        patient.weight = obj.value(QStringLiteral("weight")).toString();

        const QJsonArray filesArray = obj.value(QStringLiteral("attachedFiles")).toArray();
        for (const QJsonValue &val : filesArray) {
            if (val.isString()) {
                patient.attachedFiles.append(val.toString());
            }
        }

        const QJsonArray drugsArray = obj.value(QStringLiteral("drugs")).toArray();
        for (const QJsonValue &val : drugsArray) {
            if (val.isString()) {
                if (!val.toString().trimmed().isEmpty())
                    patient.drugs.append(val.toString().trimmed());
            }
        }

        return patient;
    }
};

#endif // PATIENT_H
