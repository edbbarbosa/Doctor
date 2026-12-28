#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include "doctor.h"

#include <QMainWindow>
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QLineEdit>
#include <QPushButton>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QCheckBox>

class LoginDialog : public QDialog
{
    Q_OBJECT
public:
    explicit LoginDialog(QWidget *parent = nullptr);
    ~LoginDialog() override = default;

    Doctor loggedDoctor() const {
        return m_loggedDoctor;
    }
signals:
    void doctorAuthenticated(const Doctor &doctor);
private slots:
    void handleLogin();
    void handleRegister();
private:
    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QPushButton *registerButton;
    QPushButton *loginButton;

    QVector<Doctor> m_doctors;
    Doctor m_loggedDoctor;

    QString doctorsFilePath() const;
    void loadDoctors();
    void saveDoctors();

};

#endif // LOGINDIALOG_H
