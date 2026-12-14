#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "account.h"
#include "mediacard.h"
#include <QMainWindow>
#include <functional>
#include <vector>

class QGridLayout;
class QLabel;
class QPushButton;
class QTableWidget;

namespace media {

class MainWindow : public QMainWindow {
public:
    MainWindow(Database& database, const Account& account);

    void setSwitchAction(const function<void()>& action) {
        switchAction = action;
    }

private:
    QPushButton* addActionButton(QGridLayout& group, const QString& title, function<void()> action);

    void showCards(const vector<MediaCard>& cards);
    void refresh();
    void add();
    void edit();
    void remove();
    void search();
    void sortCards();
    void filter();
    void summary();
    void report();
    void createUser();

    function<void()> switchAction;

    bool requestNumber(const QString& title, string& number);

    void applyOrder(vector<MediaCard>& cards) const;

    string MediaCard::* sortKey = &MediaCard::number;
    bool sortDescending = false;
    bool sortEnabled = false;

    Database& database;
    Account account;
    QTableWidget* table;
    QLabel* recordCount;
};

}

#endif
