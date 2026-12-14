#include "selectionfile.h"
#include "access.h"
#include "crypto.h"
#include "errors.h"
#include <QByteArray>
#include <QDataStream>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <utility>

namespace media{

static const QByteArray fileHeader("MediaAccess Selection 1\n");
static const string cipherLabel = "MediaAccess/selection/1";
static constexpr qsizetype maxFileSize = 32 * 1024 * 1024 + 64;
static constexpr qsizetype cipherOverhead = 28;

QDir dataDirectory(){
    const auto configured = qEnvironmentVariable("MEDIAACCESS_SELECTION_DIR");

    if (!configured.isEmpty()){
        return QDir(configured);
    }

    return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/MediaAccess");
}

void saveSelectionFile(const vector<MediaCard>& cards, const Account& account){
    QByteArray payload;
    QDataStream stream(&payload, QIODevice::WriteOnly);
    stream.setVersion(QDataStream::Qt_6_0);

    for (const auto& card : cards){
        stream << QByteArray::fromStdString(card.number)
        << QByteArray::fromStdString(card.name)
        << QByteArray::fromStdString(card.type)
        << QByteArray::fromStdString(card.level)
        << QByteArray::fromStdString(card.place)
        << QByteArray::fromStdString(card.date)
        << QByteArray::fromStdString(card.status);

        if (stream.status() != QDataStream::Ok){
            throw DataError("Не удалось подготовить выборку");
        }

        if (payload.size() > maxFileSize - 128){
            throw DataError("Бинарная выборка превышает 32 МиБ");
        }
    }

    const auto encrypted = seal(payload.toStdString(), account.key, cipherLabel);
    const auto directory = dataDirectory();

    if (!directory.exists() && !QDir().mkpath(directory.absolutePath())){
        throw DataError("Не удалось создать каталог для selection.bin");
    }

    QSaveFile file(directory.filePath("selection.bin"));

    if (!file.open(QIODevice::WriteOnly) || !file.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner) || file.write(fileHeader) != fileHeader.size() || file.write(encrypted.data(), encrypted.size()) != static_cast<qint64>(encrypted.size()) || !file.commit()){
        throw DataError("Не удалось сохранить selection.bin");
    }
}

optional<vector<MediaCard>> loadSelectionFile(const Account& account){
    const auto path = dataDirectory().filePath("selection.bin");

    if (!QFileInfo::exists(path)){
        return nullopt;
    }

    QFile file(path);

    if (!file.open(QIODevice::ReadOnly)){
        throw DataError("Не удалось открыть selection.bin");
    }

    const auto bytes = file.read(maxFileSize + 1);

    if (file.error() != QFileDevice::NoError){
        throw DataError("Не удалось прочитать selection.bin");
    }

    if (bytes.size() > maxFileSize || !bytes.startsWith(fileHeader) || bytes.size() < fileHeader.size() + cipherOverhead){
        throw DataError("Неверный формат selection.bin");
    }

    const auto payload = QByteArray::fromStdString(unseal(bytes.mid(fileHeader.size()).toStdString(), account.key, cipherLabel));

    QDataStream stream(payload);
    stream.setVersion(QDataStream::Qt_6_0);

    vector<MediaCard> cards;

    while (!stream.atEnd()){
        QByteArray number, name, type, level, place, date, status;

        stream >> number >> name >> type >> level >> place >> date >> status;

        if (stream.status() != QDataStream::Ok){
            throw DataError("Неверный формат selection.bin");
        }

        MediaCard card{number.toStdString(), name.toStdString(), type.toStdString(), level.toStdString(), place.toStdString(), date.toStdString(), status.toStdString()};

        checkCard(card);

        if (canAccess(card, account.clearance)){
            cards.push_back(move(card));
        }
    }

    return cards;
}

}
