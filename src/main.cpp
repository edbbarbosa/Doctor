#include "mainwindow.h"
#include "logindialog.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    //Doctor::ensureDefaultAdmin();

    while(true) {
        LoginDialog login;
        if (login.exec() != QDialog::Accepted)
            return 0;

        const Doctor loggedDoctor = login.loggedDoctor();
        MainWindow w(loggedDoctor);

        const QString doctorLabel = loggedDoctor.name.trimmed().isEmpty()
                                        ? loggedDoctor.username
                                        : loggedDoctor.name;


        w.setWindowTitle(QString("Main Window — Dr %1").arg(login.loggedDoctor().name));
        w.show();

        const int exitCode = a.exec();

        if (w.closeReason() == MainWindow::CloseReason::Logout)
            continue;

        return exitCode;
    }


    return a.exec();
}
