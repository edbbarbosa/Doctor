#ifndef DOCTOR_H
#define DOCTOR_H

#include <QString>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QCryptographicHash>
#include <QUuid>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QVector>
#include <optional>

struct Doctor {
    QString id;
    QString name;
    QString username;
    QString specialty;
    QString passwordHash;
    QString role = QStringLiteral("doctor");

    bool isAdmin() const {
        return role.compare(QStringLiteral("admin"), Qt::CaseInsensitive) == 0;
    }

    static QString hashPassword(const QString &plainPassword) {
        const QByteArray bytes = QCryptographicHash::hash(
            plainPassword.toUtf8(),
            QCryptographicHash::Sha256
            );
        return QString::fromLatin1(bytes.toHex());
    }

    QJsonObject toJson() const {
        QJsonObject obj;
        obj[QStringLiteral("id")] = id.trimmed().isEmpty()
                                        ? QUuid::createUuid().toString(QUuid::WithoutBraces)
                                        : id;
        obj[QStringLiteral("name")] = name;
        obj[QStringLiteral("username")] = username;
        obj[QStringLiteral("specialty")] = specialty;
        obj[QStringLiteral("passwordHash")] = passwordHash;
        obj[QStringLiteral("role")] = role.trimmed().isEmpty()
                                          ? QStringLiteral("doctor")
                                          : role.trimmed().toLower();
        return obj;
    }

    static Doctor fromJson(const QJsonObject &obj) {
        Doctor d;
        d.id = obj.value(QStringLiteral("id")).toString().trimmed();
        d.name = obj.value(QStringLiteral("name")).toString();
        d.username = obj.value(QStringLiteral("username")).toString();
        d.specialty = obj.value(QStringLiteral("specialty")).toString();
        d.passwordHash = obj.value(QStringLiteral("passwordHash")).toString();
        const QString loadedRole = obj.value(QStringLiteral("role")).toString().trimmed().toLower();
        d.role = loadedRole.isEmpty() ? QStringLiteral("doctor") : loadedRole;
        return d;
    }

    static QString storageFilePath() {
        const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dataDir);
        return QDir(dataDir).filePath(QStringLiteral("doctors.json"));
    }

    static QVector<Doctor> loadAll(QString *errorOut = nullptr) {
        QVector<Doctor> list;
        const QString path = storageFilePath();
        QFile file(path);
        if (!file.exists())
            return list;

        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            if (errorOut)
                *errorOut = file.errorString();
            return list;
        }

        QJsonParseError err;
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
        if (err.error != QJsonParseError::NoError || !doc.isArray()) {
            if (errorOut)
                *errorOut = err.errorString();
            return list;
        }

        for (const QJsonValue &v : doc.array()) {
            if (v.isObject())
                list.append(Doctor::fromJson(v.toObject()));
        }
        return list;
    }

    static bool saveAll(const QVector<Doctor> &doctors, QString *errorOut = nullptr) {
        QJsonArray arr;
        for (const Doctor &d : doctors)
            arr.append(d.toJson());

        const QString path = storageFilePath();
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
            if (errorOut)
                *errorOut = file.errorString();
            return false;
        }

        file.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
        return true;
    }

    /*
    static void ensureDefaultAdmin() {
        QString err;
        QVector<Doctor> list = loadAll(&err);

        for (const Doctor &d : list)
            if (d.isAdmin())
                return;

        Doctor admin;
        admin.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        admin.name = QStringLiteral("Administrator");
        admin.username = QStringLiteral("admin");
        admin.specialty = QStringLiteral("Administration");
        admin.role = QStringLiteral("admin");
        admin.passwordHash = hashPassword(QStringLiteral("admin123"));

        list.append(admin);
        saveAll(list, &err);
    }
    */

    static std::optional<Doctor> authenticateDoctor(const QString &username, const QString &plainPassword) {
        const QString user = username.trimmed();
        const QString hash = Doctor::hashPassword(plainPassword);
        const QVector<Doctor> doctors = Doctor::loadAll();

        for (const Doctor &d : doctors)
            if (d.username.compare(user, Qt::CaseInsensitive) == 0 && d.passwordHash == hash)
                return d;

        return std::nullopt;
    }

    static bool removeByUsername(const QString &username, QString *errorOut = nullptr) {
        const QString target = username.trimmed();
        if (target.isEmpty())
            return false;

        QVector<Doctor> list = loadAll(errorOut);
        const int oldSize = list.size();

        list.erase(
            std::remove_if(list.begin(), list.end(),
                           [&target](const Doctor &d){
                               return d.username.compare(target, Qt::CaseInsensitive) == 0;
                           }),
            list.end()
            );

        if (list.size() == oldSize)
            return false;

        return saveAll(list, errorOut);
    }

    static bool removeById(const QString &id, QString *errorOut = nullptr) {
        const QString target = id.trimmed();
        if (target.isEmpty())
            return false;

        QVector<Doctor> list = loadAll(errorOut);
        const int oldSize = list.size();

        list.erase(
            std::remove_if(list.begin(), list.end(),
                           [&target](const Doctor &d) {
                               return d.id.trimmed() == target;
                           }),
            list.end()
            );

        if (list.size() == oldSize)
            return false;

        return saveAll(list, errorOut);
    }
};

#endif // DOCTOR_H
