#include "logindialog.h"

LoginDialog::LoginDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(tr("Doctor Login"));
    setModal(true);
    resize(340, 180);

    loadDoctors();

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    QFormLayout *formLayout = new QFormLayout;

    usernameEdit = new QLineEdit(this);
    usernameEdit->setPlaceholderText(tr("Username"));

    passwordEdit = new QLineEdit(this);
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setPlaceholderText(tr("Password"));

    formLayout->addRow(tr("User:"), usernameEdit);
    formLayout->addRow(tr("Password:"), passwordEdit);

    loginButton = new QPushButton(tr("Login"), this);
    loginButton->setDefault(true); // Permite pressionar Enter

    registerButton = new QPushButton(tr("Register New Doctor"), this);

    QHBoxLayout *btnLayout = new QHBoxLayout;
    btnLayout->addWidget(registerButton);
    btnLayout->addStretch();
    btnLayout->addWidget(loginButton);

    mainLayout->addLayout(formLayout);
    mainLayout->addLayout(btnLayout);

    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::handleLogin);
    connect(registerButton, &QPushButton::clicked, this, &LoginDialog::handleRegister);
}

QString LoginDialog::doctorsFilePath() const {
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    return QDir(dataDir).filePath(QStringLiteral("doctors.json"));
}

void LoginDialog::loadDoctors() {
    QFile file(doctorsFilePath());
    if (!file.exists() || !file.open(QIODevice::ReadOnly | QIODevice::Text))
        return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    if (!doc.isArray())
        return;

    m_doctors.clear();
    for (const QJsonValue &val : doc.array()) {
        if (val.isObject())
            m_doctors.append(Doctor::fromJson(val.toObject()));
    }
}

void LoginDialog::saveDoctors() {
    QJsonArray array;
    for (const Doctor &d : m_doctors) {
        array.append(d.toJson());
    }

    QFile file(doctorsFilePath());
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::warning(this, tr("Error"), tr("Unable to save doctors file."));
        return;
    }

    file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    file.close();
}

void LoginDialog::handleLogin() {
    const QString user = usernameEdit->text().trimmed();
    const QString pass = passwordEdit->text();

    if (user.isEmpty() || pass.isEmpty()) {
        QMessageBox::warning(this, tr("Login"), tr("Please fill in both username and password."));
        return;
    }

    loadDoctors();

    if (const auto doc = Doctor::authenticateDoctor(user, pass)) {
        m_loggedDoctor = *doc;
        accept();
        return;
    }

    QMessageBox::warning(this, tr("Login Failed"), tr("Invalid username or password."));
    passwordEdit->clear();
    passwordEdit->setFocus();
}

void LoginDialog::handleRegister() {
    QDialog regDialog(this);
    regDialog.setWindowTitle(tr("Register Account"));
    QFormLayout form(&regDialog);

    QLineEdit *nameEdit = new QLineEdit(&regDialog);
    QLineEdit *userEdit = new QLineEdit(&regDialog);
    QLineEdit *specEdit = new QLineEdit(&regDialog);
    QLineEdit *passEdit = new QLineEdit(&regDialog);
    passEdit->setEchoMode(QLineEdit::Password);

    QCheckBox *adminCheck = new QCheckBox(tr("Administrator account"), &regDialog);
    QLineEdit *masterKeyEdit = new QLineEdit(&regDialog);
    masterKeyEdit->setEchoMode(QLineEdit::Password);
    masterKeyEdit->setPlaceholderText(tr("Admin setup key"));
    masterKeyEdit->setEnabled(false);

    connect(adminCheck, &QCheckBox::toggled, &regDialog,
            [masterKeyEdit, specEdit](bool checked) {
                masterKeyEdit->setEnabled(checked);
                if (checked && specEdit->text().trimmed().isEmpty()) {
                    specEdit->setText(QStringLiteral("Administration"));
                }
            });

    form.addRow(tr("Full Name:"), nameEdit);
    form.addRow(tr("Username:"), userEdit);
    form.addRow(tr("Specialty:"), specEdit);
    form.addRow(tr("Password:"), passEdit);
    form.addRow(adminCheck);
    form.addRow(tr("Setup Key:"), masterKeyEdit);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &regDialog);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &regDialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &regDialog, &QDialog::reject);

    if (regDialog.exec() != QDialog::Accepted)
        return;

    const QString name = nameEdit->text().trimmed();
    const QString username = userEdit->text().trimmed();
    const QString specialty = specEdit->text().trimmed();
    const QString password = passEdit->text();
    const bool isAdmin = adminCheck->isChecked();

    if (name.isEmpty() || username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, tr("Register"),
                             tr("Name, username, and password are required."));
        return;
    }

    if (isAdmin) {
        const QString masterKey = masterKeyEdit->text();
        const QString expectedKeyHash = Doctor::hashPassword(QStringLiteral("admin"));
        if (masterKey.isEmpty() || Doctor::hashPassword(masterKey) != expectedKeyHash) {
            QMessageBox::warning(this, tr("Permission denied"),
                                 tr("Invalid administrator setup key."));
            return;
        }
    }

    QString err;
    QVector<Doctor> doctors = Doctor::loadAll(&err);
    if (!err.isEmpty()) {
        QMessageBox::warning(this, tr("Error"), tr("Unable to load accounts:\n%1").arg(err));
        return;
    }

    for (const Doctor &existing : doctors) {
        if (existing.username.compare(username, Qt::CaseInsensitive) == 0) {
            QMessageBox::warning(this, tr("Register"),
                                 tr("This username is already registered."));
            return;
        }
    }

    Doctor newDoc;
    newDoc.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    newDoc.name = name;
    newDoc.username = username;
    newDoc.specialty = specialty;
    newDoc.role = isAdmin ? QStringLiteral("admin") : QStringLiteral("doctor");
    newDoc.passwordHash = Doctor::hashPassword(password);

    doctors.append(newDoc);
    if (!Doctor::saveAll(doctors, &err)) {
        QMessageBox::warning(this, tr("Error"), tr("Unable to save account:\n%1").arg(err));
        return;
    }

    m_doctors = doctors;
    usernameEdit->setText(newDoc.username);
    passwordEdit->clear();
    passwordEdit->setFocus();

    QMessageBox::information(
        this,
        tr("Success"),
        isAdmin ? tr("Administrator account created. You can now log in.")
                : tr("Doctor account created. You can now log in.")
        );
}
