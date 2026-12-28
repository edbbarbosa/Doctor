#include "managedoctorsdialog.h"

ManageDoctorsDialog::ManageDoctorsDialog(const QString &currentDoctorId,
                                         bool currentDoctorIsAdmin,
                                         QWidget *parent)
    : QDialog(parent),
    m_currentDoctorId(currentDoctorId),
    m_currentDoctorIsAdmin(currentDoctorIsAdmin)
{
    setWindowTitle(tr("Manage Doctor Accounts"));
    resize(620, 340);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    table = new QTableWidget(0, 3, this);
    table->setHorizontalHeaderLabels({
        tr("Name"),
        tr("Username"),
        tr("Specialty")
    });
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setStretchLastSection(true);

    editButton = new QPushButton(tr("Edit Account"));
    deleteButton = new QPushButton(tr("Delete Account"));
    QPushButton *closeButton = new QPushButton(tr("Close"));
    editButton->setEnabled(false);
    deleteButton->setEnabled(false);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addWidget(editButton);
    buttonLayout->addWidget(deleteButton);
    buttonLayout->addStretch();
    buttonLayout->addWidget(closeButton);

    mainLayout->addWidget(table);
    mainLayout->addLayout(buttonLayout);

    connect(editButton, &QPushButton::clicked, this, &ManageDoctorsDialog::editSelectedDoctor);
    connect(deleteButton, &QPushButton::clicked, this, &ManageDoctorsDialog::deleteSelectedDoctor);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    connect(table, &QTableWidget::itemSelectionChanged, this, &ManageDoctorsDialog::updateButtons);
    connect(table, &QTableWidget::cellDoubleClicked, this, [this](int, int)
            {
                editSelectedDoctor();
            });

    QString err;
    doctors = Doctor::loadAll(&err);
    if (!err.isEmpty())
        QMessageBox::warning(this, tr("Error"), tr("Could not load doctors:\n%1").arg(err));

    reloadTable();
}

bool ManageDoctorsDialog::currentDoctorDeleted() const {
    return m_currentDoctorDeleted;
}

std::optional<Doctor> ManageDoctorsDialog::updatedCurrentDoctor() const {
    return m_updatedCurrentDoctor;
}

void ManageDoctorsDialog::reloadTable() {
    table->setRowCount(doctors.size());
    for (int i = 0; i < doctors.size(); ++i) {
        const Doctor &d = doctors.at(i);
        table->setItem(i, 0, new QTableWidgetItem(d.name));
        table->setItem(i, 1, new QTableWidgetItem(d.username));
        table->setItem(i, 2, new QTableWidgetItem(d.specialty));
    }
    updateButtons();
}

void ManageDoctorsDialog::editSelectedDoctor() {
    const int row = table->currentRow();
    if (row < 0 || row >= doctors.size())
        return;

    Doctor &doc = doctors[row];
    if (!isCurrentDoctor(doc)) {
        QMessageBox::information(
            this,
            tr("Permission Denied"),
            tr("You can only edit your own doctor account.")
            );
        return;
    }

    QDialog dlg(this);
    dlg.setWindowTitle(tr("Edit Doctor Account"));
    QFormLayout form(&dlg);

    QLineEdit *nameEdit = new QLineEdit(doc.name, &dlg);
    QLineEdit *userEdit = new QLineEdit(doc.username, &dlg);
    QLineEdit *specEdit = new QLineEdit(doc.specialty, &dlg);
    QLineEdit *passEdit = new QLineEdit(&dlg);
    passEdit->setEchoMode(QLineEdit::Password);
    passEdit->setPlaceholderText(tr("Leave blank to keep current password"));

    form.addRow(tr("Full Name:"), nameEdit);
    form.addRow(tr("Username:"), userEdit);
    form.addRow(tr("Specialty:"), specEdit);
    form.addRow(tr("New Password:"), passEdit);

    QComboBox *roleCombo = nullptr;
    if (m_currentDoctorIsAdmin) {
        roleCombo = new QComboBox(&dlg);
        roleCombo->addItem(tr("Doctor"), QStringLiteral("doctor"));
        roleCombo->addItem(tr("Admin"), QStringLiteral("admin"));

        roleCombo->setCurrentIndex(doc.isAdmin() ? 1 : 0);
        if (doc.isAdmin() && adminCount() <= 1)
            roleCombo->setEnabled(false);

        form.addRow(tr("Role:"), roleCombo);
    }

    QPushButton *saveBtn = new QPushButton(tr("Save Changes"), &dlg);
    form.addRow(saveBtn);
    connect(saveBtn, &QPushButton::clicked, &dlg, &QDialog::accept);

    if (dlg.exec() != QDialog::Accepted)
        return;

    const QString newName = nameEdit->text().trimmed();
    const QString newUser = userEdit->text().trimmed();
    const QString newSpec = specEdit->text().trimmed();
    const QString newRole = (roleCombo && roleCombo->isEnabled())
                                ? roleCombo->currentData().toString().trimmed().toLower()
                                : doc.role;

    if (newName.isEmpty() || newUser.isEmpty()) {
        QMessageBox::warning(this, tr("Validation"), tr("Name and username are required."));
        return;
    }

    const bool wasAdmin = doc.isAdmin();
    const bool willBeAdmin = (newRole == QStringLiteral("admin"));
    if (wasAdmin && !willBeAdmin && adminCount() <= 1) {
        QMessageBox::warning(
            this,
            tr("Validation"),
            tr("You cannot demote the last administrator account.")
            );
        return;
    }

    for (int i = 0; i < doctors.size(); ++i) {
        if (i != row && doctors[i].username.compare(newUser, Qt::CaseInsensitive) == 0) {
            QMessageBox::warning(this, tr("Validation"), tr("Username is already in use."));
            return;
        }
    }

    doc.name = newName;
    doc.username = newUser;
    doc.specialty = newSpec;
    doc.role = newRole.isEmpty() ? QStringLiteral("doctor") : newRole;
    if (!passEdit->text().isEmpty())
        doc.passwordHash = Doctor::hashPassword(passEdit->text());

    QString err;
    if (!Doctor::saveAll(doctors, &err)) {
        QMessageBox::warning(this, tr("Error"), tr("Unable to save changes:\n%1").arg(err));
        return;
    }

    if (doc.id == m_currentDoctorId)
        m_updatedCurrentDoctor = doc;

    reloadTable();
    table->selectRow(row);
}

void ManageDoctorsDialog::deleteSelectedDoctor() {
    const int row = table->currentRow();
    if (row < 0 || row >= doctors.size())
        return;

    const Doctor target = doctors.at(row);

    if (!canDeleteDoctor(target)) {
        QMessageBox::information(
            this,
            tr("Permission Denied"),
            tr("You do not have permission to delete this account.")
            );
        return;
    }

    if (doctors.size() <= 1) {
        QMessageBox::information(this, tr("Delete Account"), tr("At least one doctor account must remain."));
        return;
    }

    if (target.isAdmin() && adminCount() <= 1) {
        QMessageBox::information(
            this,
            tr("Delete Account"),
            tr("The last administrator account cannot be deleted.")
            );
        return;
    }

    const bool isSelf = isCurrentDoctor(target);
    const QString msg = isSelf
                            ? tr("You are about to delete your own account (\"%1\"). You will be logged out. Continue?").arg(target.username)
                            : tr("Are you sure you want to delete doctor \"%1\" (%2)?").arg(target.name, target.username);

    const auto reply = QMessageBox::question(
        this, tr("Delete Account"), msg, QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (reply != QMessageBox::Yes)
        return;

    doctors.removeAt(row);

    QString err;
    if (!Doctor::saveAll(doctors, &err)) {
        QMessageBox::warning(this, tr("Error"), tr("Unable to save changes:\n%1").arg(err));
        return;
    }

    if (isSelf) {
        m_currentDoctorDeleted = true;
        accept();
        return;
    }

    reloadTable();
}

void ManageDoctorsDialog::updateButtons() {
    const int row = table->currentRow();
    const bool hasSelection = (row >= 0 && row < doctors.size());
    if (!hasSelection) {
        editButton->setEnabled(false);
        deleteButton->setEnabled(false);
        return;
    }

    const Doctor &target = doctors.at(row);
    editButton->setEnabled(canEditDoctor(target));
    deleteButton->setEnabled(canDeleteTarget(target));
}

bool ManageDoctorsDialog::isCurrentDoctor(const Doctor &doc) const {
    return !m_currentDoctorId.isEmpty() && doc.id == m_currentDoctorId;
}

bool ManageDoctorsDialog::canEditDoctor(const Doctor &doc) const {
    return m_currentDoctorIsAdmin || isCurrentDoctor(doc);
}

bool ManageDoctorsDialog::canDeleteDoctor(const Doctor &doc) const {
    return m_currentDoctorIsAdmin || isCurrentDoctor(doc);
}

int ManageDoctorsDialog::adminCount() const {
    int count = 0;
    for (const Doctor &d : doctors) {
        if (d.isAdmin())
            ++count;
    }
    return count;
}

bool ManageDoctorsDialog::canDeleteTarget(const Doctor &target) const {
    if (!canDeleteDoctor(target))
        return false;
    if (doctors.size() <= 1)
        return false;
    if (target.isAdmin() && adminCount() <= 1) // use `if (target.isAdmin())` para bloquear sempre
        return false;
    return true;
}

