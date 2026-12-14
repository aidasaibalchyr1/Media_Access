#include "mainwindow.h"
#include "catalogdb.h"
#include "catalogqueries.h"
#include "reportfile.h"
#include <QCalendarWidget>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStatusBar>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <array>
#include <exception>

namespace media{

static const QStringList columns{
    "Инвентарный номер", "Наименование", "Тип", "Уровень",
    "Место хранения", "Дата учёта", "Статус"
};

static const char windowStyle[] = R"(
    QWidget#workspace{
        background: #f0f4f8;
    }

    QWidget#heading{
        background: #17314b;
        border-radius: 12px;
    }

    QLabel#headingTitle{
        color: #ffffff;
        font-size: 24px;
        font-weight: 700;
    }

    QLabel#clearance{
        color: #e2eff7;
        background: #284963;
        border-radius: 6px;
        padding: 6px 12px;
    }

    QGroupBox#actionGroup{
        background: #ffffff;
        border: 1px solid #d6e0e9;
        border-radius: 10px;
        margin-top: 12px;
        color: #243b52;
        font-weight: 600;
    }

    QGroupBox#actionGroup::title{
        subcontrol-origin: margin;
        left: 12px;
        padding: 0 5px;
        background: #f0f4f8;
    }

    QPushButton{
        background: #ffffff;
        color: #243b52;
        border: 1px solid #bfccd9;
        border-radius: 6px;
        min-height: 24px;
        padding: 4px 10px;
    }

    QPushButton:hover{
        background: #e8f2f7;
        border-color: #6b8da5;
    }

    QPushButton:pressed{
        background: #d7e8f2;
    }

    QPushButton:focus{
        border-color: #087c79;
    }

    QPushButton#primaryAction{
        background: #08726f;
        color: #ffffff;
        border-color: #08726f;
        font-weight: 600;
    }

    QPushButton#primaryAction:hover{
        background: #0a827d;
    }

    QPushButton#deleteAction{
        color: #982c3a;
    }

    QPushButton#exitAction{
        background: #17314b;
        color: #ffffff;
        border-color: #8ca4b9;
    }

    QPushButton#exitAction:hover{
        background: #284963;
    }

    QTableWidget{
        background: #ffffff;
        alternate-background-color: #f3f7fa;
        color: #182d41;
        border: 1px solid #d6e0e9;
        selection-background-color: #cce7eb;
        selection-color: #132d40;
    }

    QHeaderView::section{
        background: #e4ecf4;
        color: #243b52;
        font-weight: 600;
        padding: 8px;
        border: none;
        border-right: 1px solid #d6e0e9;
        border-bottom: 1px solid #c5d3e1;
    }

    QStatusBar{
        background: #f0f4f8;
    }

    QLabel#recordCount{
        color: #40586e;
        padding-left: 12px;
    }

    QDialog{
        background: #f7fafc;
    }

    QDialog QLabel{
        color: #243b52;
    }

    QLineEdit, QComboBox{
        background: #ffffff;
        color: #182d41;
        border: 1px solid #9eafbf;
        border-radius: 6px;
        min-height: 24px;
        padding: 4px 8px;
    }

    QLineEdit:focus, QComboBox:focus{
        border-color: #08726f;
    }
)";

static QGridLayout& addActionGroup(QHBoxLayout& toolbar, const QString& title){
    auto* box = new QGroupBox(title);
    box->setObjectName("actionGroup");

    auto* group = new QGridLayout(box);
    group->setContentsMargins(10, 12, 10, 10);
    group->setSpacing(7);
    group->setColumnStretch(0, 1);
    group->setColumnStretch(1, 1);

    toolbar.addWidget(box, 1);

    return *group;
}

static array<string, 7> cardFields(const MediaCard& card){
    return {card.number, card.name, card.type, card.level, card.place, card.date, card.status};
}

static bool requestText(QWidget* parent, const QString& title, const QString& label, string& result){
    bool accepted = false;
    QString input = QInputDialog::getText(parent, title, label, QLineEdit::Normal, {}, &accepted);

    if (accepted){
        result = input.toUtf8().toStdString();
    }

    return accepted;
}

static QStringList allowedLevels(int clearance){
    QStringList levels;

    for (int level = 0; level <= clearance; ++level){
        levels.append(QString::number(level));
    }

    return levels;
}

static QStringList fieldValues(const vector<MediaCard>& cards, string MediaCard::* field){
    QStringList values;

    for (const MediaCard& card : cards){
        values.append(QString::fromStdString(card.*field));
    }

    values.removeDuplicates();
    values.sort();

    return values;
}

static void fillChoices(QComboBox& box, const QStringList& choices, const string& value){
    box.addItems(choices);
    box.setCurrentIndex(box.findText(QString::fromStdString(value)));
}

static void addDictionaryRow(QFormLayout& form, QComboBox& box, const QString& field){
    auto* button = new QPushButton("Добавить…");
    button->setAutoDefault(false);

    auto* row = new QHBoxLayout;
    row->addWidget(&box, 1);
    row->addWidget(button);

    form.addRow(field, row);

    auto* parent = form.parentWidget();

    QObject::connect(button, &QPushButton::clicked, &box, [&box, field, parent]{
        bool accepted = false;
        auto value = QInputDialog::getText(parent, "Новое значение", field, QLineEdit::Normal, {}, &accepted).trimmed();

        if (!accepted || value.isEmpty()){
            return;
        }

        int index = box.findText(value, Qt::MatchFixedString);

        if (index == -1){
            box.addItem(value);
            index = box.count() - 1;
        }

        box.setCurrentIndex(index);
    });
}

static bool saveCardFromDialog(QWidget* parent, Database& database, const MediaCard& card, const Account& account, bool editing){
    auto cards = loadCards(database, account);

    QDialog dialog(parent);
    dialog.setWindowTitle("Карточка носителя");
    dialog.setMinimumWidth(560);

    QFormLayout form(&dialog);
    form.setContentsMargins(20, 20, 20, 20);
    form.setVerticalSpacing(9);

    QLineEdit number(QString::fromStdString(card.number));
    QLineEdit name(QString::fromStdString(card.name));
    QLineEdit date(editing ? QString::fromStdString(card.date) : QDate::currentDate().toString(Qt::ISODate));
    QComboBox type, level, place, status;
    QCalendarWidget calendar;
    QPushButton calendarButton("Выбрать дату");

    calendarButton.setAutoDefault(false);
    number.setReadOnly(editing);
    number.setPlaceholderText("Н-001");
    date.setPlaceholderText("ГГГГ-ММ-ДД");
    type.setPlaceholderText("Выберите тип");
    place.setPlaceholderText("Выберите место");
    status.setPlaceholderText("Выберите статус");

    fillChoices(type, fieldValues(cards, &MediaCard::type), card.type);
    fillChoices(place, fieldValues(cards, &MediaCard::place), card.place);
    fillChoices(status, {"На хранении", "Выдан", "Списан"}, card.status);

    level.addItems(allowedLevels(account.clearance));
    level.setPlaceholderText("Выберите уровень");
    level.setCurrentIndex(-1);

    if (editing){
        level.setCurrentText(QString::fromStdString(card.level));
    }

    calendar.hide();

    QObject::connect(&calendarButton, &QPushButton::clicked, &dialog, [&]{
        calendar.setSelectedDate(QDate::fromString(date.text(), Qt::ISODate));
        calendar.setVisible(calendar.isHidden());
    });

    QObject::connect(&calendar, &QCalendarWidget::clicked, &dialog, [&](QDate selected){
        date.setText(selected.toString(Qt::ISODate));
        calendar.hide();
    });

    form.addRow(columns.at(0), &number);
    form.addRow(columns.at(1), &name);
    addDictionaryRow(form, type, columns.at(2));
    form.addRow("Уровень доступа", &level);
    addDictionaryRow(form, place, columns.at(4));
    form.addRow(columns.at(5), &date);
    form.addRow(&calendarButton);
    form.addRow(&calendar);
    form.addRow(columns.at(6), &status);

    QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons.button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons.button(QDialogButtonBox::Save)->setObjectName("primaryAction");
    buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");

    form.addRow(&buttons);

    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&]{
        MediaCard entered{
            normalizeNumber(number.text().toStdString()),
            name.text().trimmed().toStdString(),
            type.currentText().trimmed().toStdString(),
            level.currentText().toStdString(),
            place.currentText().trimmed().toStdString(),
            date.text().trimmed().toStdString(),
            status.currentText().trimmed().toStdString()
        };

        try{
            if (editing){
                editCard(database, entered, account);
            }
            else{
                addCard(database, entered, account);
            }

            dialog.accept();
        }
        catch (const exception& error){
            QMessageBox::warning(&dialog, "Карточка носителя", QString::fromUtf8(error.what()));
        }
    });

    return dialog.exec() == QDialog::Accepted;
}

MainWindow::MainWindow(Database& currentDatabase, const Account& currentAccount)
    : database(currentDatabase), account(currentAccount), table(new QTableWidget), recordCount(new QLabel){
    setWindowTitle("Учёт носителей информации");
    resize(1180, 690);
    setStyleSheet(QString::fromUtf8(windowStyle));

    auto* body = new QWidget;
    body->setObjectName("workspace");

    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(16, 16, 16, 8);
    layout->setSpacing(12);

    setCentralWidget(body);

    auto* heading = new QWidget;
    heading->setObjectName("heading");

    auto* headingLayout = new QHBoxLayout(heading);
    headingLayout->setContentsMargins(16, 13, 16, 13);

    auto* title = new QLabel(windowTitle());
    title->setObjectName("headingTitle");

    auto login = QString::fromStdString(account.login);

    if (login.size() > 18){
        login = login.left(18) + "…";
    }

    auto* clearance = new QLabel(login.isEmpty() ? QString("Допуск %1").arg(account.clearance) : QString("%1 · Допуск %2").arg(login).arg(account.clearance));
    clearance->setObjectName("clearance");

    auto* exit = new QPushButton("Выход");
    exit->setObjectName("exitAction");

    connect(exit, &QPushButton::clicked, this, &MainWindow::close);

    headingLayout->addWidget(title, 1);
    headingLayout->addWidget(clearance);

    auto* change = new QPushButton("Сменить аккаунт");

    connect(change, &QPushButton::clicked, this, [this]{
        if (switchAction){
            switchAction();
        }
    });

    if (account.clearance == 2){
        auto* user = new QPushButton("Добавить аккаунт");
        connect(user, &QPushButton::clicked, this, [this]{ createUser(); });
        headingLayout->addWidget(user);
    }

    headingLayout->addWidget(change);
    headingLayout->addWidget(exit);
    clearance->setToolTip(QString::fromStdString(account.login));
    layout->addWidget(heading);

    auto* toolbar = new QHBoxLayout;
    toolbar->setSpacing(12);

    layout->addLayout(toolbar);
    layout->addWidget(table, 1);

    recordCount->setObjectName("recordCount");
    statusBar()->addWidget(recordCount);

    table->setColumnCount(columns.size() + 1);
    table->setHorizontalHeaderLabels(QStringList{"№"} + columns);

    auto* header = table->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setStretchLastSection(true);

    const array<int, 8> widths{46, 170, 185, 145, 90, 145, 122, 115};

    for (size_t column = 0; column < widths.size(); ++column){
        header->resizeSection(static_cast<int>(column), widths[column]);
    }

    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(34);
    table->setShowGrid(false);
    table->setAlternatingRowColors(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);

    auto& catalog = addActionGroup(*toolbar, "Каталог");

    addActionButton(catalog, "Добавить", [this]{ add(); })->setObjectName("primaryAction");
    addActionButton(catalog, "Показать каталог", [this]{ refresh(); });
    addActionButton(catalog, "Изменить", [this]{ edit(); });
    addActionButton(catalog, "Удалить", [this]{ remove(); })->setObjectName("deleteAction");

    auto& processing = addActionGroup(*toolbar, "Обработка");

    addActionButton(processing, "Поиск", [this]{ search(); });
    addActionButton(processing, "Сортировка", [this]{ sortCards(); });
    addActionButton(processing, "Фильтрация", [this]{ filter(); });
    addActionButton(processing, "Сводка", [this]{ summary(); });

    auto& selections = addActionGroup(*toolbar, "Выборки");

    addActionButton(selections, "Сформировать выборку", [this]{
        string type;

        if (!requestText(this, "Выборка", "Тип носителя", type)){
            return;
        }

        auto count = saveSelection(database, type, account);
        QMessageBox::information(this, "Выборка", QString("Сохранено в selection.bin. Карточек: %1").arg(count));
    });

    addActionButton(selections, "Открыть выборку", [this]{ showCards(loadSelection(database, account)); });
    addActionButton(selections, "Отчёт за период", [this]{ report(); });

    showCards(loadCards(database, account));
}

QPushButton* MainWindow::addActionButton(QGridLayout& group, const QString& title, function<void()> action){
    auto* button = new QPushButton(title);
    int index = group.count();

    group.addWidget(button, index / 2, index % 2);

    connect(button, &QPushButton::clicked, this, [this, action]{
        try{
            action();
        }
        catch (const exception& error){
            QMessageBox::warning(this, "MediaAccess", QString::fromUtf8(error.what()));
        }
    });

    return button;
}

void MainWindow::showCards(const vector<MediaCard>& cards){
    table->setRowCount(cards.size());
    table->clearSelection();
    table->setCurrentCell(-1, -1);

    for (size_t i = 0; i < cards.size(); ++i){
        auto* rowNumber = new QTableWidgetItem(QString::number(i + 1));
        rowNumber->setTextAlignment(Qt::AlignCenter);
        table->setItem(i, 0, rowNumber);

        auto values = cardFields(cards[i]);

        for (size_t j = 0; j < values.size(); ++j){
            auto text = QString::fromStdString(values[j]);
            auto* item = new QTableWidgetItem(text);
            item->setToolTip(text);

            if (j == 3 || j == 5){
                item->setTextAlignment(Qt::AlignCenter);
            }

            table->setItem(i, j + 1, item);
        }
    }

    recordCount->setText(QString("Записей в таблице: %1").arg(cards.size()));
}

void MainWindow::refresh(){
    auto cards = loadCards(database, account);

    applyOrder(cards);
    showCards(cards);

    if (cards.empty()){
        QMessageBox::information(this, "Каталог", "Доступные записи отсутствуют");
    }
}

void MainWindow::add(){
    if (saveCardFromDialog(this, database, MediaCard{}, account, false)){
        refresh();
    }
}

bool MainWindow::requestNumber(const QString& title, string& number){
    const auto row = table->currentRow();

    if (row >= 0 && table->item(row, 1) && table->item(row, 1)->isSelected()){
        number = table->item(row, 1)->text().toStdString();
        return true;
    }

    return requestText(this, title, "Инвентарный номер", number);
}

void MainWindow::edit(){
    string number;

    if (!requestNumber("Изменение", number)){
        return;
    }

    MediaCard card;

    if (!findCard(database, number, card, account)){
        QMessageBox::information(this, "Изменение", "Доступная запись не найдена");
        return;
    }

    if (saveCardFromDialog(this, database, card, account, true)){
        refresh();
    }
}

void MainWindow::remove(){
    string number;

    if (!requestNumber("Удаление", number)){
        return;
    }

    QMessageBox confirmation(QMessageBox::Question, "Удаление", "Удалить карточку " + QString::fromStdString(number) + "?", QMessageBox::Yes | QMessageBox::No, this);

    confirmation.button(QMessageBox::Yes)->setText("Удалить");
    confirmation.button(QMessageBox::No)->setText("Отмена");
    confirmation.setDefaultButton(QMessageBox::No);

    if (confirmation.exec() != QMessageBox::Yes){
        return;
    }

    removeCard(database, number, account);
    refresh();
}

void MainWindow::search(){
    string number;

    if (!requestText(this, "Поиск", "Инвентарный номер", number)){
        return;
    }

    MediaCard card;

    if (findCard(database, number, card, account)){
        showCards({card});
    }
    else{
        QMessageBox::information(this, "Поиск", "Доступная запись не найдена");
    }
}

void MainWindow::sortCards(){
    bool accepted;
    QStringList fields{"Инвентарный номер", "Тип", "Уровень", "Дата учёта"};

    auto field = QInputDialog::getItem(this, "Сортировка", "Поле", fields, 0, false, &accepted);

    if (!accepted){
        return;
    }

    QStringList orders{"По возрастанию", "По убыванию"};

    auto order = QInputDialog::getItem(this, "Сортировка", "Направление", orders, 0, false, &accepted);

    if (!accepted){
        return;
    }

    auto cards = loadCards(database, account);

    array<string MediaCard::*, 4> keys{&MediaCard::number, &MediaCard::type, &MediaCard::level, &MediaCard::date};

    sortKey = keys.at(fields.indexOf(field));
    sortDescending = order == orders.at(1);
    sortEnabled = true;

    applyOrder(cards);
    showCards(cards);
}

void MainWindow::applyOrder(vector<MediaCard>& cards) const{
    if (!sortEnabled){
        return;
    }

    stable_sort(cards.begin(), cards.end(), [this](const MediaCard& a, const MediaCard& b){
        return sortDescending ? b.*sortKey < a.*sortKey : a.*sortKey < b.*sortKey;
    });
}

void MainWindow::filter(){
    bool accepted;
    QStringList fields{"Тип", "Статус", "Уровень"};

    auto field = QInputDialog::getItem(this, "Фильтр", "Поле", fields, 0, false, &accepted);

    if (!accepted){
        return;
    }

    auto cards = loadCards(database, account);

    array<string MediaCard::*, 3> keys{&MediaCard::type, &MediaCard::status, &MediaCard::level};

    auto key = keys.at(fields.indexOf(field));
    auto choices = key == &MediaCard::level ? allowedLevels(account.clearance) : fieldValues(cards, key);

    if (choices.isEmpty()){
        showCards(cards);
        QMessageBox::information(this, "Фильтр", "Доступные записи отсутствуют");
        return;
    }

    auto choice = QInputDialog::getItem(this, "Фильтр", "Значение поля", choices, 0, false, &accepted);

    if (!accepted){
        return;
    }

    string value = choice.toStdString();

    cards.erase(remove_if(cards.begin(), cards.end(), [&value, key](const MediaCard& card){
                    return card.*key != value;
                }), cards.end());

    applyOrder(cards);
    showCards(cards);

    if (cards.empty()){
        QMessageBox::information(this, "Фильтр", "Совпадений нет");
    }
}

void MainWindow::summary(){
    string type;

    if (!requestText(this, "Сводка", "Тип носителя (пусто — все типы)", type)){
        return;
    }

    auto cards = loadCards(database, account);

    if (!type.empty()){
        cards = filterByType(cards, type);
    }

    auto counts = countByLevel(cards);

    QString text;
    size_t total = 0;

    for (int level = 0; level <= account.clearance; ++level){
        text += QString("Уровень %1 — %2\n").arg(level).arg(counts[level]);
        total += counts[level];
    }

    QMessageBox::information(this, "Сводка", text + QString("Всего — %1").arg(total));
}

void MainWindow::createUser(){
    QDialog dialog(this);
    dialog.setWindowTitle("Добавление аккаунта");
    dialog.setMinimumWidth(450);

    QFormLayout form(&dialog);
    QLineEdit login, password, repeat;
    QComboBox clearance;

    clearance.addItems({"0", "1", "2"});

    password.setEchoMode(QLineEdit::Password);
    repeat.setEchoMode(QLineEdit::Password);

    form.addRow("Логин", &login);
    form.addRow("Пароль", &password);
    form.addRow("Повторите пароль", &repeat);
    form.addRow("Уровень допуска", &clearance);

    QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Save)->setText("Создать");
    buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&]{
        if (password.text() != repeat.text()){
            QMessageBox::warning(&dialog, "Аккаунт", "Пароли не совпадают");
            return;
        }

        try{
            addAccount(database, account, login.text().toUtf8().toStdString(), password.text().toUtf8().toStdString(), clearance.currentIndex());
            dialog.accept();
        }
        catch (const exception& error){
            QMessageBox::warning(&dialog, "Аккаунт", QString::fromUtf8(error.what()));
        }
    });

    if (dialog.exec() == QDialog::Accepted){
        QMessageBox::information(this, "Аккаунт", "Учётная запись создана");
    }
}

void MainWindow::report(){
    QDialog dialog(this);
    dialog.setWindowTitle("Отчёт за период");
    dialog.setMinimumWidth(440);

    QFormLayout form(&dialog);

    const auto today = QDate::currentDate();

    QDateEdit start(today.addMonths(-1)), end(today);

    const auto format = QString("dd.MM.yyyy");

    start.setDisplayFormat(format);
    end.setDisplayFormat(format);
    start.setCalendarPopup(true);
    end.setCalendarPopup(true);

    form.addRow("Дата начала", &start);
    form.addRow("Дата окончания", &end);

    QLabel note("В отчёт попадут доступные карточки по дате учёта. " "Файл JSON содержит открытые данные. Храните его в защищённой папке.");

    note.setWordWrap(true);
    form.addRow(&note);

    QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons.button(QDialogButtonBox::Save)->setText("Сохранить отчёт");
    buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");

    form.addRow(&buttons);

    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&]{
        try{
            auto name = saveReport(database, account, start.date(), end.date());
            QMessageBox::information(&dialog, "Отчёт", "Сохранён в папке reports: " + name);
            dialog.accept();
        }
        catch (const exception& error){
            QMessageBox::warning(&dialog, "Отчёт", QString::fromUtf8(error.what()));
        }
    });

    dialog.exec();
}

}
