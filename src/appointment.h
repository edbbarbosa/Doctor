#ifndef APPOINTMENT_H
#define APPOINTMENT_H

#include <QString>
#include <QJsonObject>

struct Appointment {
    QString id;
    QString patientName;
    QString patientPhone;
    QString patientId;
    QString doctorId;
    QString date;
    QString time;
    QString doctor;
    QString specialty;
    QString status;
    QString notes;

    QJsonObject toJson() const {
        QJsonObject obj;
        obj["id"] = id;
        obj["patientName"] = patientName;
        obj["patientPhone"] = patientPhone;
        obj["patientId"] = patientId;
        obj["doctorId"] = doctorId;
        obj["date"] = date;
        obj["time"] = time;
        obj["doctor"] = doctor;
        obj["specialty"] = specialty;
        obj["status"] = status;
        obj["notes"] = notes;
        return obj;
    }

    static Appointment fromJson(const QJsonObject &obj) {
        Appointment a;
        a.id = obj.value("id").toString();
        a.patientName = obj.value("patientName").toString();
        a.patientPhone = obj.value("patientPhone").toString();
        a.patientId = obj.value("patientId").toString();
        a.doctorId = obj.value("doctorId").toString();
        a.date = obj.value("date").toString();
        a.time = obj.value("time").toString();
        a.doctor = obj.value("doctor").toString();
        a.specialty = obj.value("specialty").toString();
        a.status = obj.value("status").toString("Scheduled");
        a.notes = obj.value("notes").toString();
        return a;
    }
};

#endif // APPOINTMENT_H
