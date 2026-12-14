#include "reportfile.h"
#include "catalogdb.h"
#include "errors.h"
#include "selectionfile.h"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

namespace media{

QString saveReport(Database& database, const Account& account, const QDate& start, const QDate& end){
    if (!start.isValid() || !end.isValid() || start > end){
        throw InputError("Дата начала должна быть не позднее даты окончания");
    }

    QJsonArray records;
    auto cards = loadCards(database, account);

    for (const auto& card : cards){
        auto date = QDate::fromString(QString::fromStdString(card.date), Qt::ISODate);

        if (date < start || date > end){
            continue;
        }

        records.append(QJsonObject{
            {"№", static_cast<int>(records.size() + 1)},
            {"Инвентарный номер", QString::fromStdString(card.number)},
            {"Наименование", QString::fromStdString(card.name)},
            {"Тип носителя", QString::fromStdString(card.type)},
            {"Уровень конфиденциальности", card.level[0] - '0'},
            {"Место хранения", QString::fromStdString(card.place)},
            {"Дата учёта", date.toString(Qt::ISODate)},
            {"Статус", QString::fromStdString(card.status)}
        });
    }

    QJsonObject report{
        {"Название", "Отчёт по носителям информации"},
        {"Начало периода", start.toString(Qt::ISODate)},
        {"Конец периода", end.toString(Qt::ISODate)},
        {"Количество записей", static_cast<int>(records.size())},
        {"Карточки", records}
    };

    auto directory = dataDirectory();

    if (!directory.mkpath("reports")){
        throw DataError("Не удалось создать папку отчётов");
    }

    auto name = QString("report-%1.json").arg(QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz"));
    auto path = directory.filePath("reports/" + name);
    const auto bytes = QJsonDocument(report).toJson(QJsonDocument::Indented);

    QSaveFile file(path);

    if (!file.open(QIODevice::WriteOnly) || !file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner) || file.write(bytes) != bytes.size() || !file.commit()){
        throw DataError("Не удалось сохранить отчёт");
    }

    return name;
}

}
