#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "patient.h"
#include "appointment.h"
#include "doctor.h"

#include <QMainWindow>
#include <QListWidget>
#include <QVBoxLayout>
#include <QVector>
#include <QPushButton>
#include <QCheckBox>
#include <QString>
#include <QWidget>
#include <QTableWidget>
#include <QCompleter>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(const Doctor &currentDoctor, QWidget *parent = nullptr);
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    enum class CloseReason {
        ExitApp,
        Logout
    };

    CloseReason closeReason() const {
        return m_closeReason;
    }

signals:
    void logoutRequested();

private slots:
    void addNewPatient();
    void removeSelectedPatient();
    void openEditorForItem(QListWidgetItem *item);
    void openPatientProfileFromTable(int row, int column);
    void addAppointment();
    void cancelSelectedAppointment();
    void rescheduleSelectedAppointment();
    void refreshAppointmentsTable();
    void removeSelectedAppointment();

private:
    QString storageFilePath() const;
    void loadPeopleFromJson();
    void savePeopleToJson();
    void refreshPeopleList();
    void openEditorAtIndex(int index);
    void updateRemoveButtonState();
    void syncAppointmentPatientInfo(const QString &oldName,
                                    const QString &oldPhone,
                                    const Patient &updatedPatient);

    QString appointmentsFilePath() const;
    void loadAppointmentsFromJson();
    void saveAppointmentsToJson();
    void migrateAppointmentPatientIds();
    bool hasConflict(const Appointment &candidate) const;
    int findPatientIndexForAppointment(const Appointment &appointment) const;
    void requestLogout();
    bool isCurrentDoctorAdmin() const;
    bool isAppointmentOwnedByCurrentDoctor(const Appointment &appointment) const;
    bool canManageAppointment(const Appointment &appointment) const;
    bool canRemoveAppointment(const Appointment &appointment) const;
    void updateAppointmentButtonsState();
    void updateRemoveAppointmentButtonState();

    QTabWidget *mainTabs = nullptr;
    QPushButton *addAppointmentButton = nullptr;
    QPushButton *cancelAppointmentButton = nullptr;
    QPushButton *rescheduleAppointmentButton = nullptr;
    QPushButton *removeAppointmentButton = nullptr;
    QTableWidget *appointmentsTable = nullptr;
    QVector<Appointment> appointments;

    QPushButton *addPatientButton;
    QPushButton *removePatientButton;
    QListWidget *peopleListWidget;
    QVector<Patient> people;

    Doctor currentDoctor;
    QCheckBox *onlyMyAppointmentsCheck;
    QVector<int> visibleAppointmentRows;

    CloseReason m_closeReason = CloseReason::ExitApp;
};

#endif // MAINWINDOW_H
