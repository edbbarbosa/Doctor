#ifndef EDITORPATIENTWINDOW_H
#define EDITORPATIENTWINDOW_H

#include "patient.h"

#include <QMainWindow>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMenu>
#include <QMenuBar>
#include <QTextEdit>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QCloseEvent>
#include <QFontDialog>
#include <QInputDialog>
#include <QStyle>
#include <QTabWidget>
#include <QWidget>
#include <QFormLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QDesktopServices>
#include <QFileInfo>
#include <QUrl>
#include <QStandardPaths>
#include <QDateEdit>
#include <QComboBox>
#include <QLabel>

class EditorPatientWindow : public QMainWindow
{
    Q_OBJECT

    QTextEdit *textEdit;
signals:
    void patientUpdated(const Patient &patient);

private:
    void loadPatient(const Patient &patient);
    void loadPhoto(const QString &path);
    Patient collectPatientData() const;
    void emitPatientUpdated();

    bool saveToThePath(const QString &path);
    QString path;
    QString photoPath;
    QLineEdit *nameEdit;
    QLineEdit *addressEdit;
    QLineEdit *telephoneEdit;
    QLineEdit *zipCodeEdit;
    QLineEdit *heightEdit;
    QLineEdit *weightEdit;
    QLineEdit *drugsEdit;
    QDateEdit *dob;
    QComboBox *bloodType;
    QLabel *photoLabel;
    QListWidget *attachmentsList;
    QListWidget *drugsList;
    QStringList attachedFiles;
    QStringList drugs;

    std::optional<double> heightInMetres(const QString &originalText);
    void validateHeight();

private slots:
    void changeFont();
    void find();
    void replace();
    void wordWrap(bool);
    void about();

public:
    explicit EditorPatientWindow(const Patient &patient, QWidget *parent = nullptr);
    explicit EditorPatientWindow(QWidget *parent = nullptr);
    ~EditorPatientWindow();
};

#endif // EDITORPATIENTWINDOW_H
