#include "editorpatientwindow.h"

EditorPatientWindow::EditorPatientWindow(const Patient &patient, QWidget *parent)
    : EditorPatientWindow(parent)
{
    loadPatient(patient);
}

EditorPatientWindow::EditorPatientWindow(QWidget *parent)
    : QMainWindow(parent, Qt::Window)
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle(tr("Editor"));

    QTabWidget *tabs = new QTabWidget(this);

    // descTab
    QWidget *descTab = new QWidget;
    tabs->addTab(descTab, tr("Description"));
    QVBoxLayout *descLayout = new QVBoxLayout(descTab);
    textEdit = new QTextEdit(this);
    descLayout->addWidget(textEdit);

    connect(textEdit, &QTextEdit::textChanged, this, &EditorPatientWindow::emitPatientUpdated);

    // infoTab
    QWidget *infoTab = new QWidget;
    tabs->addTab(infoTab, tr("Information"));
    QHBoxLayout *infoHLayout = new QHBoxLayout(infoTab);
    QVBoxLayout *infoVLayout = new QVBoxLayout;
    QFormLayout *formLayout = new QFormLayout;

    nameEdit = new QLineEdit;
    addressEdit = new QLineEdit;
    telephoneEdit = new QLineEdit;
    zipCodeEdit = new QLineEdit;

    dob = new QDateEdit(this);
    dob->setDisplayFormat("dd/MM/yyyy");
    dob->setCalendarPopup(true);

    bloodType = new QComboBox;
    bloodType->addItem("A+");
    bloodType->addItem("A-");
    bloodType->addItem("B+");
    bloodType->addItem("B-");
    bloodType->addItem("AB+");
    bloodType->addItem("AB-");
    bloodType->addItem("O+");
    bloodType->addItem("O-");

    heightEdit = new QLineEdit;
    const QRegularExpression regexDigit(
        R"(^\s*\d*(?:[.,]\d*)?\s*(?:c(?:m)?)?\s*$|^$|^\s*\d+(?:[.,]\d+)?\s*m\s*$)",
        QRegularExpression::CaseInsensitiveOption
        );
    heightEdit->setValidator(new QRegularExpressionValidator(regexDigit, heightEdit));

    weightEdit = new QLineEdit;

    photoLabel = new QLabel;
    photoLabel->setFixedSize(120, 120);
    photoLabel->setAlignment(Qt::AlignCenter);
    photoLabel->setFrameShape(QFrame::Box);
    photoLabel->setText(tr("Without photo"));

    QPushButton *choosePhotoBtn = new QPushButton(tr("Choose photo"));
    QPushButton *removePhotoBtn = new QPushButton(tr("Remove photo"));

    QVBoxLayout *photoLayout = new QVBoxLayout;
    photoLayout->setSpacing(8);
    photoLayout->addWidget(photoLabel);
    photoLayout->addWidget(choosePhotoBtn);
    photoLayout->addWidget(removePhotoBtn);

    formLayout->addRow(tr("Name:"), nameEdit);
    formLayout->addRow(tr("Address:"), addressEdit);
    formLayout->addRow(tr("Telephone:"), telephoneEdit);
    formLayout->addRow(tr("Zip code:"), zipCodeEdit);
    formLayout->addRow(tr("Date of birth:"), dob);
    formLayout->addRow(tr("Blood type:"), bloodType);
    formLayout->addRow(tr("Height:"), heightEdit);
    formLayout->addRow(tr("Weight:"), weightEdit);

    infoVLayout->addLayout(formLayout);

    QVBoxLayout *photoColumnLayout = new QVBoxLayout;
    photoColumnLayout->addLayout(photoLayout);
    photoColumnLayout->addStretch();

    infoHLayout->setSpacing(16);
    infoHLayout->addLayout(infoVLayout, 1);
    infoHLayout->addLayout(photoColumnLayout, 0);

    connect(choosePhotoBtn, &QPushButton::clicked, this, [this]() {
        photoPath = QFileDialog::getOpenFileName(
            this,
            tr("Select photo"),
            QString(),
            tr("Images (*.png *.jpg *.jpeg *.webp *.bmp)")
            );
        if (!photoPath.isEmpty()){
            loadPhoto(photoPath);
            emitPatientUpdated();
        }
    });

    connect(removePhotoBtn, &QPushButton::clicked, this, [this]() {
        photoPath = "";
        loadPhoto(photoPath);
        emitPatientUpdated();
    });

    // drugsTab
    QWidget *drugsTab = new QWidget;
    tabs->addTab(drugsTab, tr("Drugs"));
    QVBoxLayout *drugsLayout = new QVBoxLayout(drugsTab);

    drugsEdit = new QLineEdit(drugsTab);
    drugsEdit->setPlaceholderText(tr("Enter drug name (e.g., Ibuprofen 400mg)"));

    QPushButton *addDrugBtn = new QPushButton(tr("Add drug"));
    QPushButton *removeDrugBtn = new QPushButton(tr("Delete selected drug"));
    drugsList = new QListWidget(drugsTab);

    QHBoxLayout *drugsInputLayout = new QHBoxLayout;
    drugsInputLayout->addWidget(drugsEdit, 1);
    drugsInputLayout->addWidget(addDrugBtn);
    drugsInputLayout->addWidget(removeDrugBtn);

    drugsLayout->addLayout(drugsInputLayout);
    drugsLayout->addWidget(drugsList);

    auto addDrugFromInput = [this]() {
        const QString drugName = drugsEdit->text().trimmed();
        if (drugName.isEmpty())
            return;

        const bool alreadyExists = std::any_of(
            drugs.cbegin(), drugs.cend(),
            [&drugName](const QString &existing) {
                return existing.compare(drugName, Qt::CaseInsensitive) == 0;
            }
            );

        if (!alreadyExists) {
            drugs.append(drugName);

            QListWidgetItem *item = new QListWidgetItem(drugName, drugsList);
            item->setData(Qt::UserRole, drugName);
            item->setToolTip(drugName);
            emitPatientUpdated();
        }

        drugsEdit->clear();
        drugsEdit->setFocus();
    };

    connect(addDrugBtn, &QPushButton::clicked, this, addDrugFromInput);
    connect(drugsEdit, &QLineEdit::returnPressed, this, addDrugFromInput);

    connect(removeDrugBtn, &QPushButton::clicked, this, [this]() {
        QListWidgetItem *current = drugsList->currentItem();
        if (!current)
            return;

        const QString drugToRemove = current->data(Qt::UserRole).toString();
        drugs.removeAll(drugToRemove);
        delete current;
        emitPatientUpdated();
    });

    // documentsTab
    QWidget *documentsTab = new QWidget;
    tabs->addTab(documentsTab, tr("Documents"));
    QVBoxLayout *documentsLayout = new QVBoxLayout(documentsTab);

    QPushButton *attachBtn = new QPushButton(tr("Select (upload) document"));
    QPushButton *removeBtn = new QPushButton(tr("Delete select document"));
    attachmentsList = new QListWidget(documentsTab);

    QHBoxLayout *attachBtnsLayout = new QHBoxLayout;
    attachBtnsLayout->addWidget(attachBtn);
    attachBtnsLayout->addWidget(removeBtn);
    attachBtnsLayout->addStretch();

    documentsLayout->addLayout(attachBtnsLayout);
    documentsLayout->addWidget(attachmentsList);

    connect(attachBtn, &QPushButton::clicked, this, [this]() {
        QStringList files = QFileDialog::getOpenFileNames(
            this,
            tr("Select documents"),
            QString(),
            tr("Documents (*.pdf *.doc *.docx *.txt *.png *.jpg);;All files (*)")
            );

        for (const QString &filePath : files) {
            if (!attachedFiles.contains(filePath)) {
                attachedFiles.append(filePath);

                QListWidgetItem *item = new QListWidgetItem(QFileInfo(filePath).fileName(), attachmentsList);
                item->setData(Qt::UserRole, filePath);
                item->setToolTip(filePath);
            }
        }
        emitPatientUpdated();
    });

    connect(removeBtn, &QPushButton::clicked, this, [this]() {
        QListWidgetItem *current = attachmentsList->currentItem();
        if (!current) return;

        QString pathToRemove = current->data(Qt::UserRole).toString();
        attachedFiles.removeAll(pathToRemove);
        delete current;
        emitPatientUpdated();
    });

    connect(attachmentsList, &QListWidget::itemDoubleClicked, this, [](QListWidgetItem *item) {
        QString filePath = item->data(Qt::UserRole).toString();
        QDesktopServices::openUrl(QUrl::fromLocalFile(filePath));
    });

    connect(nameEdit, &QLineEdit::textChanged, this, &EditorPatientWindow::emitPatientUpdated);
    connect(addressEdit, &QLineEdit::textChanged, this, &EditorPatientWindow::emitPatientUpdated);
    connect(telephoneEdit, &QLineEdit::textChanged, this, &EditorPatientWindow::emitPatientUpdated);
    connect(zipCodeEdit, &QLineEdit::textChanged, this, &EditorPatientWindow::emitPatientUpdated);
    connect(dob, &QDateEdit::dateChanged, this, &EditorPatientWindow::emitPatientUpdated);
    connect(bloodType, &QComboBox::currentIndexChanged, this, [this](int) {
        emitPatientUpdated();
    });
    connect(heightEdit, &QLineEdit::textChanged, this, [this](void) {
        validateHeight();
        emitPatientUpdated();
    });
    connect(weightEdit, &QLineEdit::textChanged, this, &EditorPatientWindow::emitPatientUpdated);

    // Create menu bar
    QMenu *fileMenu = menuBar()->addMenu(tr("&File"));
    QMenu *editMenu = menuBar()->addMenu(tr("&Edit"));
    QMenu *findMenu = menuBar()->addMenu(tr("&Find"));
    QMenu *optionsMenu = menuBar()->addMenu(tr("&Options"));
    QMenu *helpMenu = menuBar()->addMenu(tr("&Help"));

    QAction *exitAction = fileMenu->addAction(tr("&Exit"));

    QAction *undoAction = editMenu->addAction(tr("&Undo"));
    QAction *redoAction = editMenu->addAction(tr("&Redo"));
    editMenu->addSeparator();
    QAction *cutAction = editMenu->addAction(tr("&Cut"));
    QAction *copyAction = editMenu->addAction(tr("&Copy"));
    QAction *pasteAction = editMenu->addAction(tr("&Paste"));
    QAction *deleteAction = editMenu->addAction(tr("&Delete"));
    QAction *selectAction = editMenu->addAction(tr("&Select all"));

    QAction *findAction = findMenu->addAction(tr("&Find"));
    QAction *replaceAction = findMenu->addAction(tr("&Replace"));

    QAction *fontAction = optionsMenu->addAction(tr("&Font"));
    QAction *wordWrapAction = optionsMenu->addAction(tr("&Word Wrap"));

    QAction *aboutAction = helpMenu->addAction(tr("&About"));

    connect(fontAction, &QAction::triggered, this, &EditorPatientWindow::changeFont);

    exitAction->setIcon(style()->standardIcon(QStyle::SP_DialogCloseButton));
    connect(exitAction, &QAction::triggered, this, &QWidget::close);

    undoAction->setIcon(style()->standardIcon(QStyle::SP_ArrowBack));
    undoAction->setShortcut(QKeySequence::Undo);
    connect(undoAction, &QAction::triggered, textEdit, &QTextEdit::undo);

    redoAction->setIcon(style()->standardIcon(QStyle::SP_ArrowForward));
    redoAction->setShortcut(QKeySequence::Redo);
    connect(redoAction, &QAction::triggered, textEdit, &QTextEdit::redo);

    cutAction->setIcon(style()->standardIcon(QStyle::SP_FileDialogDetailedView));
    cutAction->setShortcut(QKeySequence::Cut);
    connect(cutAction, &QAction::triggered, textEdit, &QTextEdit::cut);

    copyAction->setIcon(style()->standardIcon(QStyle::SP_FileIcon));
    copyAction->setShortcut(QKeySequence::Copy);
    connect(copyAction, &QAction::triggered, textEdit, &QTextEdit::copy);

    pasteAction->setIcon(style()->standardIcon(QStyle::SP_FileDialogContentsView));
    pasteAction->setShortcut(QKeySequence::Paste);
    connect(pasteAction, &QAction::triggered, textEdit, &QTextEdit::paste);

    deleteAction->setIcon(style()->standardIcon(QStyle::SP_TrashIcon));
    deleteAction->setShortcut(QKeySequence::Delete);
    connect(deleteAction, &QAction::triggered, textEdit, [=]() {
        textEdit->textCursor().removeSelectedText();
    });

    editMenu->addSeparator();

    selectAction->setShortcut(QKeySequence::SelectAll);
    connect(selectAction, &QAction::triggered, textEdit, &QTextEdit::selectAll);

    findAction->setIcon(style()->standardIcon(QStyle::SP_FileDialogContentsView));
    findAction->setShortcut(QKeySequence::Find);
    connect(findAction, &QAction::triggered, this, &EditorPatientWindow::find);

    replaceAction->setIcon(style()->standardIcon(QStyle::SP_BrowserReload));
    replaceAction->setShortcut(QKeySequence::Replace);
    connect(replaceAction, &QAction::triggered, this, &EditorPatientWindow::replace);

    wordWrapAction->setCheckable(true);
    wordWrapAction->setChecked(true);
    textEdit->setLineWrapMode(QTextEdit::WidgetWidth);
    connect(wordWrapAction, &QAction::triggered, this, &EditorPatientWindow::wordWrap);

    aboutAction->setIcon(style()->standardIcon(QStyle::SP_MessageBoxInformation));
    connect(aboutAction, &QAction::triggered, this, &EditorPatientWindow::about);

    resize(800, 500);
    setCentralWidget(tabs);
}

EditorPatientWindow::~EditorPatientWindow() {}

void EditorPatientWindow::changeFont() {
    bool ok;
    QFont selectedFont = QFontDialog::getFont(&ok, textEdit->currentFont(), this, tr("Choose Font"));
    if (ok)
        textEdit->setFont(selectedFont);
}

void EditorPatientWindow::find() {
    bool ok;
    QString term = QInputDialog::getText(this, tr("Find"), tr("Text to be searched"), QLineEdit::Normal, "", &ok);

    if (ok && !term.isEmpty()) {
        bool found = textEdit->find(term);

        if (!found) {
            textEdit->moveCursor(QTextCursor::Start);
            if (!textEdit->find(term)) {
                QMessageBox::information(this, tr("Find"), tr("The specified text was not found."));
            }
        }
    }
}

void EditorPatientWindow::replace() {
    bool ok1, ok2;

    QString target = QInputDialog::getText(this, tr("Replace"), tr("Term to find:"), QLineEdit::Normal, "", &ok1);
    if (!ok1 || target.isEmpty()) {
        return;
    }

    QString replacement = QInputDialog::getText(this, tr("Replace"), tr("Replace with:"), QLineEdit::Normal, "", &ok2);
    if (!ok2) {
        return;
    }

    QTextCursor cursor = textEdit->textCursor();
    if (cursor.hasSelection() && cursor.selectedText() == target) {
        cursor.insertText(replacement);
    } else {
        if (textEdit->find(target)) {
            textEdit->textCursor().insertText(replacement);
        } else {
            QMessageBox::information(this, tr("Replace"), tr("The specified text was not found."));
        }
    }
}

void EditorPatientWindow::wordWrap(bool checked) {
    if (checked) {
        textEdit->setLineWrapMode(QTextEdit::WidgetWidth);
    } else {
        textEdit->setLineWrapMode(QTextEdit::NoWrap);
    }
}

void EditorPatientWindow::about() {
    QMessageBox::about(this,
                       tr("About Doctor"),
                       tr("<p>A simple clinic management program.</p>"
                          "<b>GNU General Public License v3.0</b>.</p>"));
}

void EditorPatientWindow::loadPatient(const Patient &patient) {
    nameEdit->setText(patient.name);
    addressEdit->setText(patient.address);
    telephoneEdit->setText(patient.telephone);
    zipCodeEdit->setText(patient.zipCode);
    dob->setDate(QDate::fromString(patient.dob, "dd/MM/yyyy"));
    textEdit->setPlainText(patient.description);
    loadPhoto(patient.photoPath);
    heightEdit->setText(patient.height);
    weightEdit->setText(patient.weight);

    int idx = bloodType->findText(patient.bloodType);
    if (idx != -1)
        bloodType->setCurrentIndex(idx);

    attachedFiles = patient.attachedFiles;
    attachmentsList->clear();

    for (const QString &filePath : attachedFiles) {
        auto *item = new QListWidgetItem(QFileInfo(filePath).fileName(), attachmentsList);
        item->setData(Qt::UserRole, filePath);
        item->setToolTip(filePath);
    }

    drugs = patient.drugs;
    drugsList->clear();

    for (const QString &drug : drugs) {
        auto *item = new QListWidgetItem(drug, drugsList);
        item->setData(Qt::UserRole, drug);
        item->setToolTip(drug);
    }

    if (!patient.name.isEmpty()) {
        setWindowTitle(tr("Editor — %1").arg(patient.name));
    }
}

void EditorPatientWindow::loadPhoto(const QString &path) {
    QPixmap pixmap(path);
    if (pixmap.isNull()){
        photoLabel->setPixmap(QPixmap());
        photoLabel->setText("Invalid image");
        return;
    }

    photoPath = path;
    photoLabel->setPixmap(
        pixmap.scaled(
            photoLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            )
        );
}

Patient EditorPatientWindow::collectPatientData() const {
    Patient patient;
    patient.name = nameEdit->text();
    patient.address = addressEdit->text();
    patient.telephone = telephoneEdit->text();
    patient.zipCode = zipCodeEdit->text();
    patient.dob = dob->date().toString("dd/MM/yyyy");;
    patient.description = textEdit->toPlainText();
    patient.attachedFiles = attachedFiles;
    patient.bloodType = bloodType->currentText();
    patient.photoPath = photoPath;
    patient.height = heightEdit->text();
    patient.weight = weightEdit->text();
    patient.drugs = drugs;
    return patient;
}

void EditorPatientWindow::emitPatientUpdated() {
    const QString currentName = nameEdit->text().trimmed();
    setWindowTitle(currentName.isEmpty() ? tr("Editor") : tr("Editor — %1").arg(currentName));
    emit patientUpdated(collectPatientData());
}

std::optional<double> EditorPatientWindow::heightInMetres(const QString &originalText) {
    QString text = originalText.trimmed().toLower();

    static const QRegularExpression re(R"(^(\d+(?:[.,]\d+)?)\s*(cm|m)$)");
    const QRegularExpressionMatch match = re.match(text);
    if (!match.hasMatch()) {
        return std::nullopt;
    }

    const QString numberStr = match.captured(1).replace(',', '.');
    const QString unit = match.captured(2);

    bool ok = false;
    const double value = numberStr.toDouble(&ok);
    if (!ok || value <= 0.0) {
        return std::nullopt;
    }

    const double metres = (unit == "cm") ? (value / 100.0) : value;

    if (metres < 0.30 || metres > 3.00) {
        return std::nullopt;
    }

    return metres;
}

void EditorPatientWindow::validateHeight() {
    const QString text = heightEdit->text().trimmed();

    if (text.isEmpty()) {
        heightEdit->setStyleSheet("");
    }

    const auto optMetres = heightInMetres(text);
    if (!optMetres.has_value()) {
        heightEdit->setStyleSheet("QLineEdit { border: 2px solid #d93025; }");
        return;
    }

    const double metres = *optMetres;
    const double centimetres = metres * 100;
    heightEdit->setStyleSheet("");

}
