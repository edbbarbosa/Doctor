#include "mainwindow.h"
#include "editorpatientwindow.h"
#include "managedoctorsdialog.h"

MainWindow::MainWindow(const Doctor &currentDoctor, QWidget *parent)
    : MainWindow(parent)
{
    this->currentDoctor = currentDoctor;

    if (onlyMyAppointmentsCheck) {
        onlyMyAppointmentsCheck->setEnabled(!currentDoctor.name.trimmed().isEmpty());
        onlyMyAppointmentsCheck->setChecked(!currentDoctor.name.trimmed().isEmpty());
    }

    refreshAppointmentsTable();
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("Main Window"));

    QTabWidget *tabs = new QTabWidget(this);

    // appointmentsTab
    QWidget *appointmentsTab = new QWidget;
    tabs->addTab(appointmentsTab, tr("Appointments"));

    QVBoxLayout *appointmentsLayout = new QVBoxLayout(appointmentsTab);
    QHBoxLayout *appointmentsBarLayout = new QHBoxLayout;

    addAppointmentButton = new QPushButton(tr("Schedule Appointment"), appointmentsTab);
    cancelAppointmentButton = new QPushButton(tr("Cancel Appointment"), appointmentsTab);
    cancelAppointmentButton->setEnabled(false);
    rescheduleAppointmentButton = new QPushButton(tr("Reschedule Appointment"), appointmentsTab);
    rescheduleAppointmentButton->setEnabled(false);
    removeAppointmentButton = new QPushButton(tr("Remove Appointment"), appointmentsTab);
    removeAppointmentButton->setEnabled(false);

    onlyMyAppointmentsCheck = new QCheckBox(tr("Only my appointments"), appointmentsTab);
    onlyMyAppointmentsCheck->setChecked(false);
    onlyMyAppointmentsCheck->setEnabled(false);
    appointmentsBarLayout->addWidget(onlyMyAppointmentsCheck);

    connect(onlyMyAppointmentsCheck, &QCheckBox::toggled,
            this, &MainWindow::refreshAppointmentsTable);

    appointmentsBarLayout->addWidget(addAppointmentButton);
    appointmentsBarLayout->addWidget(cancelAppointmentButton);
    appointmentsBarLayout->addWidget(rescheduleAppointmentButton);
    appointmentsBarLayout->addWidget(removeAppointmentButton);
    appointmentsBarLayout->addStretch();

    appointmentsTable = new QTableWidget(0, 6, appointmentsTab);
    appointmentsTable->setHorizontalHeaderLabels({
        tr("Date"), tr("Time"), tr("Patient"), tr("Doctor"), tr("Specialty"), tr("Status")
    });
    appointmentsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    appointmentsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    appointmentsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);

    appointmentsLayout->addLayout(appointmentsBarLayout);
    appointmentsLayout->addWidget(appointmentsTable);

    loadAppointmentsFromJson();
    refreshAppointmentsTable();

    connect(addAppointmentButton, &QPushButton::clicked,
            this, &MainWindow::addAppointment);
    connect(cancelAppointmentButton, &QPushButton::clicked,
            this, &MainWindow::cancelSelectedAppointment);
    connect(rescheduleAppointmentButton, &QPushButton::clicked,
            this, &MainWindow::rescheduleSelectedAppointment);
    connect(removeAppointmentButton, &QPushButton::clicked,
            this, &MainWindow::removeSelectedAppointment);
    connect(appointmentsTable, &QTableWidget::itemSelectionChanged,
            this, [this]() {
                cancelAppointmentButton->setEnabled(appointmentsTable->currentRow() >= 0);
                rescheduleAppointmentButton->setEnabled(appointmentsTable->currentRow() >= 0);
                updateRemoveAppointmentButtonState();
    });
    connect(appointmentsTable, &QTableWidget::cellDoubleClicked,
            this, &MainWindow::openPatientProfileFromTable);

    // patientTab
    QWidget *patientTab = new QWidget;
    tabs->addTab(patientTab, tr("Patients"));

    QVBoxLayout *layout = new QVBoxLayout(patientTab);

    QHBoxLayout *topBarLayout = new QHBoxLayout;
    addPatientButton = new QPushButton(tr("New Patient"));
    removePatientButton = new QPushButton(tr("Remove Patient"));
    removePatientButton->setEnabled(false);
    topBarLayout->addWidget(addPatientButton);
    topBarLayout->addWidget(removePatientButton);
    topBarLayout->addStretch();

    peopleListWidget = new QListWidget(patientTab);

    layout->addLayout(topBarLayout);
    layout->addWidget(peopleListWidget);

    setCentralWidget(tabs);
    resize(420, 320);

    loadPeopleFromJson();
    migrateAppointmentPatientIds();
    refreshPeopleList();

    connect(addPatientButton, &QPushButton::clicked,
            this, &MainWindow::addNewPatient);
    connect(removePatientButton, &QPushButton::clicked,
            this, &MainWindow::removeSelectedPatient);
    connect(peopleListWidget, &QListWidget::itemSelectionChanged,
            this, &MainWindow::updateRemoveButtonState);
    connect(peopleListWidget, &QListWidget::currentItemChanged,
            this, [this](QListWidgetItem *, QListWidgetItem *) {
                updateRemoveButtonState();
            });
    connect(peopleListWidget, &QListWidget::itemActivated,
            this, &MainWindow::openEditorForItem);

    // doctorsTab
    QWidget *doctorsTab = new QWidget;
    tabs->addTab(doctorsTab, tr("Doctors"));
    QVBoxLayout *doctorsLayout = new QVBoxLayout(doctorsTab);
    QPushButton *manageDoctorsButton = new QPushButton(tr("Manage Doctor Accounts"));
    doctorsLayout->addWidget(manageDoctorsButton, 0, Qt::AlignLeft);
    doctorsLayout->addStretch();

    connect(manageDoctorsButton, &QPushButton::clicked, this, [this]() {
        ManageDoctorsDialog dlg(currentDoctor.id, currentDoctor.isAdmin(), this);
        dlg.exec();

        if (dlg.currentDoctorDeleted()) {
            emit logoutRequested();
            close();
            return;
        }

        if (dlg.updatedCurrentDoctor().has_value()) {
            currentDoctor = *dlg.updatedCurrentDoctor();
            setWindowTitle(QStringLiteral("Main Window — Dr %1").arg(currentDoctor.name));
            refreshAppointmentsTable();
        }
    });

}

MainWindow::~MainWindow() = default;

QString MainWindow::storageFilePath() const{
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    return QDir(dataDir).filePath(QStringLiteral("people.json"));
}

void MainWindow::loadPeopleFromJson(){
    const QString filePath = storageFilePath();
    QFile file(filePath);

    if (!file.exists()) {
        savePeopleToJson();
        return;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(
            this,
            tr("Error"),
            tr("Unable to open the JSON file:\n%1").arg(filePath)
            );
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isArray()) {
        QMessageBox::warning(
            this,
            tr("invalid JSON"),
            tr("The people file is corrupted or in an invalid format:\n%1")
                .arg(parseError.errorString())
            );
        return;
    }

    people.clear();
    const QJsonArray array = doc.array();
    people.reserve(array.size());

    for (const QJsonValue &val : array) {
        if (val.isObject()) {
            people.append(Patient::fromJson(val.toObject()));
        }
    }
}

void MainWindow::savePeopleToJson() {
    QJsonArray array;
    for (const Patient &person : people) {
        array.append(person.toJson());
    }

    const QJsonDocument doc(array);
    const QString filePath = storageFilePath();

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::warning(
            this,
            tr("Error saving"),
            tr("Unable to save the data in JSON:\n%1").arg(filePath)
            );
        return;
    }

    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
}

void MainWindow::removeSelectedPatient() {
    QListWidgetItem *currentItem = peopleListWidget->currentItem();
    if (!currentItem)
        return;

    const int index = currentItem->data(Qt::UserRole).toInt();
    if (index < 0 || index >= people.size())
        return;

    const QString personName = people.at(index).name.trimmed().isEmpty()
                                   ? tr("(Without name)")
                                   : people.at(index).name.trimmed();

    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        tr("Remove Patient"),
        tr("Are you sure you want to remove \"%1\"?").arg(personName),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    if (reply != QMessageBox::Yes)
        return;

    people.removeAt(index);
    savePeopleToJson();
    refreshPeopleList();

    const int nextRow = qMin(index, peopleListWidget->count() - 1);
    if (nextRow >= 0)
        peopleListWidget->setCurrentRow(nextRow);
    else
        removePatientButton->setEnabled(false);
}

void MainWindow::refreshPeopleList(){
    peopleListWidget->clear();

    for (int i = 0; i < people.size(); ++i) {
        const Patient &patient = people.at(i);
        const QString displayName = patient.name.trimmed().isEmpty()
                                        ? tr("(Without name)")
                                        : patient.name;

        const QString label = patient.telephone.trimmed().isEmpty()
                                  ? displayName
                                  : tr("%1 — %2").arg(displayName, patient.telephone);

        QListWidgetItem *item = new QListWidgetItem(label, peopleListWidget);
        item->setData(Qt::UserRole, i);
    }
}

void MainWindow::addNewPatient() {
    Patient newPatient;
    newPatient.name = tr("New Patient");
    newPatient.id = QUuid::createUuid().toString(QUuid::WithoutBraces);

    people.append(newPatient);
    const int newIndex = people.size() - 1;

    savePeopleToJson();
    refreshPeopleList();
    peopleListWidget->setCurrentRow(newIndex);
    openEditorAtIndex(newIndex);
}


void MainWindow::openEditorForItem(QListWidgetItem *item){
    if (!item)
        return;

    const int index = item->data(Qt::UserRole).toInt();
    openEditorAtIndex(index);
}

void MainWindow::openEditorAtIndex(int index){
    if (index < 0 || index >= people.size()) {
        return;
    }

    const QString oldName = people.at(index).name.trimmed();
    const QString oldPhone = people.at(index).telephone.trimmed();

    EditorPatientWindow *editor = new EditorPatientWindow(people.at(index), this);
    connect(editor, &EditorPatientWindow::patientUpdated, this, [this, index, oldName, oldPhone](const Patient &updatedPatient) {
        if (index < 0 || index >= people.size()) {
            return;
        }
        people[index] = updatedPatient;
        savePeopleToJson();
        refreshPeopleList();

        syncAppointmentPatientInfo(oldName, oldPhone, updatedPatient);
    });

    editor->show();
    editor->raise();
    editor->activateWindow();
}

void MainWindow::updateRemoveButtonState(){
    removePatientButton->setEnabled(peopleListWidget->currentItem() != nullptr);
}

QString MainWindow::appointmentsFilePath() const {
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    return QDir(dataDir).filePath(QStringLiteral("appointments.json"));
}

bool MainWindow::hasConflict(const Appointment &candidate) const {
    const QString candId = candidate.doctorId.trimmed();

    for (const Appointment &a : appointments) {
        if (a.status == QStringLiteral("Cancelled"))
            continue;
        if (a.date != candidate.date || a.time != candidate.time)
            continue;

        const QString existingId = a.doctorId.trimmed();
        const bool sameDoctor = (!candId.isEmpty() && !existingId.isEmpty())
                                    ? (candId == existingId)
                                    : (a.doctor.trimmed().compare(candidate.doctor.trimmed(), Qt::CaseInsensitive) == 0);
        if (sameDoctor)
            return true;
    }
    return false;
}

void MainWindow::addAppointment() {
    if (people.isEmpty()) {
        QMessageBox::information(this, tr("No patients"), tr("Register a patient before scheduling."));
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(tr("Schedule Appointment"));
    QFormLayout form(&dialog);

    QComboBox *patientCombo = new QComboBox(&dialog);
    patientCombo->setEditable(true);
    patientCombo->setInsertPolicy(QComboBox::NoInsert);

    for (int i = 0; i < people.size(); ++i) {
        const Patient &p = people.at(i);
        const QString displayName = p.name.trimmed().isEmpty() ? tr("(Without name)") : p.name.trimmed();
        const QString label = p.telephone.trimmed().isEmpty()
                                  ? displayName
                                  : tr("%1 — %2").arg(displayName, p.telephone.trimmed());
        patientCombo->addItem(label, i);
    }

    QCompleter *patientCompleter = new QCompleter(patientCombo->model(), &dialog);
    patientCompleter->setCaseSensitivity(Qt::CaseInsensitive);
    patientCompleter->setFilterMode(Qt::MatchContains);
    patientCompleter->setCompletionMode(QCompleter::PopupCompletion);
    patientCombo->setCompleter(patientCompleter);

    QDateEdit *dateEdit = new QDateEdit(QDate::currentDate(), &dialog);
    dateEdit->setCalendarPopup(true);
    dateEdit->setDisplayFormat("dd/MM/yyyy");

    QTimeEdit *timeEdit = new QTimeEdit(QTime(9, 0), &dialog);
    timeEdit->setDisplayFormat("HH:mm");

    const bool isAdmin = isCurrentDoctorAdmin();

    QComboBox *doctorCombo = nullptr;
    QLineEdit *doctorEdit = nullptr;
    QLineEdit *specialtyEdit = new QLineEdit(currentDoctor.specialty, &dialog);

    const QList<Doctor> doctors = Doctor::loadAll();

    if (isAdmin && !doctors.isEmpty()) {
        doctorCombo = new QComboBox(&dialog);
        int currentIdx = -1;

        for (int i = 0; i < doctors.size(); ++i) {
            const Doctor &doc = doctors.at(i);
            const QString label = doc.name.trimmed().isEmpty() ? doc.username : doc.name.trimmed();
            doctorCombo->addItem(label, doc.id);

            const bool matchesId = !currentDoctor.id.trimmed().isEmpty() &&
                                   doc.id.trimmed() == currentDoctor.id.trimmed();
            const bool matchesName = !currentDoctor.name.trimmed().isEmpty() &&
                                     doc.name.trimmed().compare(currentDoctor.name.trimmed(), Qt::CaseInsensitive) == 0;
            if (matchesId || matchesName) {
                currentIdx = i;
            }
        }

        if (currentIdx >= 0) {
            doctorCombo->setCurrentIndex(currentIdx);
            specialtyEdit->setText(doctors.at(currentIdx).specialty.trimmed());
        } else {
            specialtyEdit->setText(doctors.first().specialty.trimmed());
        }

        connect(doctorCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
                &dialog, [doctors, specialtyEdit](int idx) {
                    if (idx >= 0 && idx < doctors.size()) {
                        specialtyEdit->setText(doctors.at(idx).specialty.trimmed());
                    }
                });

        form.addRow(tr("Doctor:"), doctorCombo);
    } else {
        doctorEdit = new QLineEdit(currentDoctor.name, &dialog);
        if (!isAdmin) {
            doctorEdit->setReadOnly(true);
            specialtyEdit->setReadOnly(true);
            doctorEdit->setToolTip(tr("Doctors can only schedule appointments for themselves."));
        }
        form.addRow(tr("Doctor:"), doctorEdit);
    }

    form.addRow(tr("Patient:"), patientCombo);
    form.addRow(tr("Date:"), dateEdit);
    form.addRow(tr("Time:"), timeEdit);
    form.addRow(tr("Specialty:"), specialtyEdit);

    QTextEdit *notesEdit = new QTextEdit(&dialog);
    notesEdit->setMaximumHeight(70);
    form.addRow(tr("Notes:"), notesEdit);

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted)
        return;

    int patientIndex = -1;
    if (patientCombo->currentIndex() >= 0) {
        patientIndex = patientCombo->currentData().toInt();
    } else {
        const QString typed = patientCombo->currentText().trimmed();
        const int matchIdx = patientCombo->findText(typed, Qt::MatchContains);
        if (matchIdx >= 0) {
            patientIndex = patientCombo->itemData(matchIdx).toInt();
        }
    }

    if (patientIndex < 0 || patientIndex >= people.size()) {
        QMessageBox::warning(this, tr("Invalid patient"), tr("Please select a registered patient."));
        return;
    }

    const Patient &selectedPatient = people.at(patientIndex);

    Appointment appointment;
    appointment.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    appointment.patientId = selectedPatient.id;
    appointment.patientName = selectedPatient.name.trimmed().isEmpty()
                                  ? tr("(Without name)")
                                  : selectedPatient.name.trimmed();
    appointment.patientPhone = selectedPatient.telephone.trimmed();
    appointment.date = dateEdit->date().toString("dd/MM/yyyy");
    appointment.time = timeEdit->time().toString("HH:mm");

    if (!isAdmin) {
        appointment.doctorId = currentDoctor.id.trimmed();
        appointment.doctor = currentDoctor.name.trimmed();
        appointment.specialty = currentDoctor.specialty.trimmed();
    } else if (doctorCombo) {
        const int docIdx = doctorCombo->currentIndex();
        appointment.doctorId = doctorCombo->currentData().toString().trimmed();
        appointment.doctor = doctorCombo->currentText().trimmed();
        appointment.specialty = specialtyEdit->text().trimmed();

        if (appointment.doctorId.isEmpty() && docIdx >= 0 && docIdx < doctors.size()) {
            appointment.doctorId = doctors.at(docIdx).id.trimmed();
        }
    } else {
        appointment.doctor = doctorEdit ? doctorEdit->text().trimmed() : QString();
        appointment.specialty = specialtyEdit->text().trimmed();

        for (const Doctor &doc : doctors) {
            if (doc.name.trimmed().compare(appointment.doctor, Qt::CaseInsensitive) == 0) {
                appointment.doctorId = doc.id.trimmed();
                break;
            }
        }
    }

    if (appointment.doctor.isEmpty()) {
        QMessageBox::warning(this, tr("Invalid doctor"), tr("Please select or enter a doctor."));
        return;
    }

    appointment.status = QStringLiteral("Scheduled");
    appointment.notes = notesEdit->toPlainText().trimmed();

    if (hasConflict(appointment)) {
        QMessageBox::warning(this, tr("Conflict"), tr("This doctor already has an appointment at that time."));
        return;
    }

    appointments.append(appointment);
    saveAppointmentsToJson();
    refreshAppointmentsTable();
}

void MainWindow::loadAppointmentsFromJson() {
    const QString filePath = appointmentsFilePath();
    QFile file(filePath);

    if (!file.exists()) {
        saveAppointmentsToJson();
        return;
    }

    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(
            this,
            tr("Error"),
            tr("Unable to open the JSON file:\n%1").arg(filePath));
        return;
    }

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    file.close();

    if (parseError.error != QJsonParseError::NoError || !doc.isArray()) {
        QMessageBox::warning(
            this,
            tr("Invalid JSON"),
            tr("The appointments file is corrupted:\n%1").arg(parseError.errorString()));
        return;
    }

    appointments.clear();
    const QJsonArray array = doc.array();
    appointments.reserve(array.size());

    for (const QJsonValue &val : array) {
        if (val.isObject())
            appointments.append(Appointment::fromJson(val.toObject()));
    }
}

void MainWindow::saveAppointmentsToJson() {
    QJsonArray array;
    for (const Appointment &a : appointments) {
        array.append(a.toJson());
    }

    const QJsonDocument doc(array);
    const QString filePath = appointmentsFilePath();

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::warning(
            this,
            tr("Error saving"),
            tr("Unable to save the appointments JSON:\n%1").arg(filePath));
        return;
    }

    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
}

void MainWindow::refreshAppointmentsTable() {
    if (!appointmentsTable)
        return;

    const bool filterByDoctor = onlyMyAppointmentsCheck &&
                                onlyMyAppointmentsCheck->isChecked() &&
                                !currentDoctor.name.trimmed().isEmpty();

    const QString doctorFilter = currentDoctor.name.trimmed();

    visibleAppointmentRows.clear();
    for (int i = 0; i < appointments.size(); ++i) {
        if (!filterByDoctor ||
            appointments.at(i).doctor.trimmed().compare(doctorFilter, Qt::CaseInsensitive) == 0) {
            visibleAppointmentRows.append(i);
        }
    }

    appointmentsTable->setRowCount(visibleAppointmentRows.size());

    for (int row = 0; row < visibleAppointmentRows.size(); ++row) {
        const Appointment &a = appointments.at(visibleAppointmentRows.at(row));

        appointmentsTable->setItem(row, 0, new QTableWidgetItem(a.date));
        appointmentsTable->setItem(row, 1, new QTableWidgetItem(a.time));
        appointmentsTable->setItem(row, 2, new QTableWidgetItem(a.patientName));
        appointmentsTable->setItem(row, 3, new QTableWidgetItem(a.doctor));
        appointmentsTable->setItem(row, 4, new QTableWidgetItem(a.specialty));
        appointmentsTable->setItem(row, 5, new QTableWidgetItem(a.status));
    }

    updateRemoveAppointmentButtonState();
}

void MainWindow::cancelSelectedAppointment() {
    if (!appointmentsTable)
        return;

    const int row = appointmentsTable->currentRow();
    if (row < 0 || row >= visibleAppointmentRows.size())
        return;

    const int appointmentIndex = visibleAppointmentRows.at(row);
    if (appointmentIndex < 0 || appointmentIndex >= appointments.size())
        return;

    const Appointment &target = appointments.at(appointmentIndex);
    if (!canManageAppointment(target)) {
        QMessageBox::warning(
            this,
            tr("Permission denied"),
            tr("You cannot cancel appointments belonging to another doctor.")
            );
        return;
    }

    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        tr("Cancel Appointment"),
        tr("Cancel the appointment for \"%1\" on %2 at %3?")
            .arg(target.patientName, target.date, target.time),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    if (reply != QMessageBox::Yes)
        return;

    appointments[appointmentIndex].status = QStringLiteral("Cancelled");
    saveAppointmentsToJson();
    refreshAppointmentsTable();
}

void MainWindow::rescheduleSelectedAppointment() {
    if (!appointmentsTable)
        return;

    const int row = appointmentsTable->currentRow();
    if (row < 0 || row >= visibleAppointmentRows.size())
        return;

    const int appointmentIndex = visibleAppointmentRows.at(row);
    if (appointmentIndex < 0 || appointmentIndex >= appointments.size())
        return;

    const Appointment &target = appointments.at(appointmentIndex);
    if (!canManageAppointment(target)) {
        QMessageBox::warning(
            this,
            tr("Permission denied"),
            tr("You cannot reschedule appointments belonging to another doctor."));
        return;
    }

    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        tr("Schedule Appointment"),
        tr("Schedule the appointment for \"%1\" on %2 at %3?")
            .arg(target.patientName, target.date, target.time),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (reply != QMessageBox::Yes)
        return;

    appointments[appointmentIndex].status = QStringLiteral("Scheduled");
    saveAppointmentsToJson();
    refreshAppointmentsTable();
}

void MainWindow::removeSelectedAppointment() {
    if (!appointmentsTable)
        return;

    const int row = appointmentsTable->currentRow();
    if (row < 0 || row >= visibleAppointmentRows.size())
        return;

    const int appointmentIndex = visibleAppointmentRows.at(row);
    if (appointmentIndex < 0 || appointmentIndex >= appointments.size())
        return;

    const Appointment &target = appointments.at(appointmentIndex);
    if (!canRemoveAppointment(target)) {
        QMessageBox::warning(
            this,
            tr("Permission denied"),
            tr("You cannot remove an appointment that belongs to another doctor.")
            );
        return;
    }

    const QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        tr("Remove Appointment"),
        tr("Are you sure you want to remove the appointment for \"%1\" on %2 at %3?")
            .arg(target.patientName, target.date, target.time),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No
        );

    if (reply != QMessageBox::Yes)
        return;

    appointments.removeAt(appointmentIndex);
    saveAppointmentsToJson();
    refreshAppointmentsTable();

    const int nextRow = qMin(row, appointmentsTable->rowCount() - 1);
    if (nextRow >= 0) {
        appointmentsTable->selectRow(nextRow);
        appointmentsTable->setCurrentCell(nextRow, 0);
    } else {
        cancelAppointmentButton->setEnabled(false);
        rescheduleAppointmentButton->setEnabled(false);
        removeAppointmentButton->setEnabled(false);
    }
}

int MainWindow::findPatientIndexForAppointment(const Appointment &appointment) const {
    const QString targetPhone = appointment.patientPhone.trimmed();
    const QString targetName = appointment.patientName.trimmed();

    if (!targetPhone.isEmpty()) {
        for (int i = 0; i < people.size(); ++i) {
            if (people.at(i).telephone.trimmed() == targetPhone &&
                (targetName.isEmpty() ||
                 people.at(i).name.trimmed().compare(targetName, Qt::CaseInsensitive) == 0)) {
                return i;
            }
        }
        for (int i = 0; i < people.size(); ++i) {
            if (people.at(i).telephone.trimmed() == targetPhone) {
                return i;
            }
        }
    }

    if (!targetName.isEmpty()) {
        for (int i = 0; i < people.size(); ++i) {
            if (people.at(i).name.trimmed().compare(targetName, Qt::CaseInsensitive) == 0) {
                return i;
            }
        }
    }

    return -1;
}

void MainWindow::openPatientProfileFromTable(int row, int column) {
    constexpr int kPatientColumn = 2;
    if (column != kPatientColumn || row < 0 || row >= visibleAppointmentRows.size()) {
        return;
    }

    const int appointmentIndex = visibleAppointmentRows.at(row);
    if (appointmentIndex < 0 || appointmentIndex >= appointments.size()) {
        return;
    }

    const Appointment &appointment = appointments.at(appointmentIndex);
    const int personIndex = findPatientIndexForAppointment(appointment);

    if (personIndex < 0) {
        QMessageBox::information(
            this,
            tr("Patient not found"),
            tr("Could not find a matching profile for \"%1\".").arg(appointment.patientName));
        return;
    }

    openEditorAtIndex(personIndex);
}

void MainWindow::syncAppointmentPatientInfo(const QString &oldName, const QString &oldPhone, const Patient &updatedPatient) {
    const QString newName = updatedPatient.name.trimmed();
    const QString newPhone = updatedPatient.telephone.trimmed();
    bool changed = false;

    for (Appointment &appointment : appointments) {
        const QString appointmentName = appointment.patientName.trimmed();
        const QString appointmentPhone = appointment.patientPhone.trimmed();

        const bool phoneMatches = !oldPhone.isEmpty() && appointmentPhone == oldPhone;
        const bool nameMatches = !oldName.isEmpty() &&
                                 appointmentName.compare(oldName, Qt::CaseInsensitive) == 0;

        const bool isSamePatient = (!oldPhone.isEmpty() && !oldName.isEmpty())
                                       ? (phoneMatches && nameMatches)
                                       : (phoneMatches || nameMatches);

        if (!isSamePatient)
            continue;

        if (!newName.isEmpty() && appointment.patientName != newName) {
            appointment.patientName = newName;
            changed = true;
        }

        if (appointment.patientPhone != newPhone) {
            appointment.patientPhone = newPhone;
            changed = true;
        }
    }

    if (changed) {
        saveAppointmentsToJson();
        refreshAppointmentsTable();
    }
}

void MainWindow::migrateAppointmentPatientIds() {
    bool peopleChanged = false;
    for (Patient &p : people) {
        if (p.id.trimmed().isEmpty()) {
            p.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            peopleChanged = true;
        }
    }

    bool appointmentsChanged = false;
    for (Appointment &a : appointments) {
        if (!a.patientId.trimmed().isEmpty()) {
            const bool exists = std::any_of(people.cbegin(), people.cend(),
                                            [&a](const Patient &p) { return p.id == a.patientId; });
            if (exists) {
                continue;
            }
        }

        const QString phone = a.patientPhone.trimmed();
        const QString name = a.patientName.trimmed();
        int matchIdx = -1;

        if (!phone.isEmpty() && !name.isEmpty()) {
            for (int i = 0; i < people.size(); ++i) {
                if (people.at(i).telephone.trimmed() == phone &&
                    people.at(i).name.trimmed().compare(name, Qt::CaseInsensitive) == 0) {
                    matchIdx = i;
                    break;
                }
            }
        }
        if (matchIdx < 0 && !phone.isEmpty()) {
            for (int i = 0; i < people.size(); ++i) {
                if (people.at(i).telephone.trimmed() == phone) {
                    matchIdx = i;
                    break;
                }
            }
        }
        if (matchIdx < 0 && !name.isEmpty()) {
            for (int i = 0; i < people.size(); ++i) {
                if (people.at(i).name.trimmed().compare(name, Qt::CaseInsensitive) == 0) {
                    matchIdx = i;
                    break;
                }
            }
        }

        if (matchIdx >= 0) {
            a.patientId = people.at(matchIdx).id;
            appointmentsChanged = true;
        }
    }

    if (peopleChanged) {
        savePeopleToJson();
    }
    if (appointmentsChanged) {
        saveAppointmentsToJson();
    }
}

void MainWindow::requestLogout() {
    m_closeReason = CloseReason::Logout;
    emit logoutRequested();
    close();
}

bool MainWindow::isCurrentDoctorAdmin() const {
    return currentDoctor.isAdmin();
}

bool MainWindow::isAppointmentOwnedByCurrentDoctor(const Appointment &appointment) const {
    const QString currentId = currentDoctor.id.trimmed();
    const QString appointmentDoctorId = appointment.doctorId.trimmed();

    if (!currentId.isEmpty() && !appointmentDoctorId.isEmpty())
        return currentId == appointmentDoctorId;

    const QString currentName = currentDoctor.name.trimmed();
    if (currentName.isEmpty())
        return false;

    return appointment.doctor.trimmed().compare(currentName, Qt::CaseInsensitive) == 0;
}

bool MainWindow::canManageAppointment(const Appointment &appointment) const {
    return isCurrentDoctorAdmin() || isAppointmentOwnedByCurrentDoctor(appointment);
}

void MainWindow::updateAppointmentButtonsState() {
    if (!appointmentsTable)
        return;

    const int row = appointmentsTable->currentRow();
    const bool hasValidSelection = (row >= 0 && row < visibleAppointmentRows.size());

    if (!hasValidSelection) {
        cancelAppointmentButton->setEnabled(false);
        rescheduleAppointmentButton->setEnabled(false);
        removeAppointmentButton->setEnabled(false);
        return;
    }

    const int appointmentIndex = visibleAppointmentRows.at(row);
    if (appointmentIndex < 0 || appointmentIndex >= appointments.size()) {
        cancelAppointmentButton->setEnabled(false);
        rescheduleAppointmentButton->setEnabled(false);
        removeAppointmentButton->setEnabled(false);
        return;
    }

    const bool canManage = canManageAppointment(appointments.at(appointmentIndex));
    cancelAppointmentButton->setEnabled(canManage);
    rescheduleAppointmentButton->setEnabled(canManage);
    removeAppointmentButton->setEnabled(canManage);
}

bool MainWindow::canRemoveAppointment(const Appointment &appointment) const {
    if (currentDoctor.isAdmin()) {
        return true;
    }

    const QString currentId = currentDoctor.id.trimmed();
    const QString apptDoctorId = appointment.doctorId.trimmed();
    if (!currentId.isEmpty() && !apptDoctorId.isEmpty()) {
        return currentId == apptDoctorId;
    }

    const QString currentName = currentDoctor.name.trimmed();
    if (currentName.isEmpty()) {
        return false;
    }

    return appointment.doctor.trimmed().compare(currentName, Qt::CaseInsensitive) == 0;
}

void MainWindow::updateRemoveAppointmentButtonState() {
    if (!appointmentsTable || !removeAppointmentButton)
        return;

    const int row = appointmentsTable->currentRow();
    const bool valid = (row >= 0 && row < visibleAppointmentRows.size());
    if (!valid) {
        removeAppointmentButton->setEnabled(false);
        return;
    }

    const int idx = visibleAppointmentRows.at(row);
    const bool allowed = (idx >= 0 && idx < appointments.size()) &&
                         canRemoveAppointment(appointments.at(idx));
    removeAppointmentButton->setEnabled(allowed);
}
