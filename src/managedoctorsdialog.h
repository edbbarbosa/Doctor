#ifndef MANAGEDOCTORSDIALOG_H
#define MANAGEDOCTORSDIALOG_H

#include "doctor.h"
#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QVector>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QHeaderView>
#include <QComboBox>

class ManageDoctorsDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ManageDoctorsDialog(const QString &currentDoctorId,
                                 bool currentDoctorIsAdmin = false,
                                 QWidget *parent = nullptr);
    bool currentDoctorDeleted() const;
    std::optional<Doctor> updatedCurrentDoctor() const;
private slots:
    void editSelectedDoctor();
    void deleteSelectedDoctor();
    void updateButtons();

private:
    void reloadTable();
    bool isCurrentDoctor(const Doctor &doc) const;
    bool canEditDoctor(const Doctor &doc) const;
    bool canDeleteDoctor(const Doctor &doc) const;
    int adminCount() const;
    bool canDeleteTarget(const Doctor &target) const;


    QString m_currentDoctorId;
    bool m_currentDoctorIsAdmin = false;
    QVector<Doctor> doctors;
    QTableWidget *table;
    QPushButton *editButton;
    QPushButton *deleteButton;

    bool m_currentDoctorDeleted = false;
    std::optional<Doctor> m_updatedCurrentDoctor;
};

#endif // MANAGEDOCTORSDIALOG_H
