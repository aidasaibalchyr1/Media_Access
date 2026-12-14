#include "account.h"
#include "mainwindow.h"
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QTimer>
#include <memory>
#include <functional>
#include <QLineEdit>
#include <QLocale>
#include <QLibraryInfo>
#include <QTranslator>
#include "database.h"
#include <QMessageBox>
#include <QPushButton>
#include <exception>

using namespace media;

static bool loginDialog(Database& database, Account& account){
    bool setup = !hasAccount(database);
    QDialog dialog;
    dialog.setWindowTitle(setup ? "Настройка учётной записи" : "Вход в MediaAccess");
    dialog.setMinimumWidth(450);

    QFormLayout form(&dialog);
    QLineEdit login, password, repeat;
    QComboBox clearance;

    password.setEchoMode(QLineEdit::Password);
    repeat.setEchoMode(QLineEdit::Password);

    form.addRow("Логин", &login);
    form.addRow("Пароль", &password);

    if (setup){
        clearance.addItems({"0", "1", "2"});
        clearance.setCurrentIndex(2);
        form.addRow("Повторите пароль", &repeat);
        form.addRow("Уровень допуска", &clearance);
    }

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Ok)->setText(setup ? "Создать" : "Войти");
    buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
    form.addRow(&buttons);

    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&]{
        try{
            auto name = login.text().toUtf8().toStdString();
            auto secret = password.text().toUtf8().toStdString();

            if (setup){
                if (password.text() != repeat.text()){
                    QMessageBox::warning(&dialog, "Вход", "Пароли не совпадают");
                    return;
                }

                createAccount(database, name, secret, clearance.currentIndex());
            }

            account = signIn(database, name, secret);
            dialog.accept();
        }
        catch (const exception& error){
            QMessageBox::warning(&dialog, "Вход", QString::fromUtf8(error.what()));
        }
    });

    return dialog.exec() == QDialog::Accepted;
}

int main(int argc, char* argv[]){
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);

    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));

    QTranslator translator;

    if (translator.load("qtbase_ru", QLibraryInfo::path(QLibraryInfo::TranslationsPath))){
        app.installTranslator(&translator);
    }

    try{
        Database database;

        unique_ptr<MainWindow> window;
        function<void()> openSession;

        openSession = [&]{
            try{
                app.setQuitOnLastWindowClosed(false);
                window.reset();

                Account account;

                if (!loginDialog(database, account)){
                    app.quit();
                    return;
                }

                window = make_unique<MainWindow>(database, account);

                window->setSwitchAction([&]{
                    app.setQuitOnLastWindowClosed(false);
                    window->hide();
                    QTimer::singleShot(0, &app, openSession);
                });

                app.setQuitOnLastWindowClosed(true);
                window->show();
            }
            catch (const exception& error){
                QMessageBox::critical(nullptr, "MediaAccess", QString::fromUtf8(error.what()));
                app.exit(1);
            }
        };

        QTimer::singleShot(0, &app, openSession);

        return app.exec();
    }
    catch (const exception& error){
        QMessageBox::critical(nullptr, "MediaAccess", QString::fromUtf8(error.what()));
        return 1;
    }
}
