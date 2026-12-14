#include "catalogdb.h"
#include "access.h"
#include "crypto.h"
#include "database.h"
#include "errors.h"
#include "selectionfile.h"
#include <utility>

namespace media{

static string dictionaryLabel(const string& field, const string& tag){
    return "MediaAccess/PostgreSQL/dictionary/" + field + "/" + tag;
}

static string dictionaryId(Database& database, const char* queryFile, const string& field, const string& name, const string& key){
    auto tag = searchTag(name, key, field);
    auto cipher = seal(name, key, dictionaryLabel(field, tag));

    return database.query(queryFile, {tag, toHex(cipher)}).front().front();
}

static string cardLabel(const string& numberTag, const string& level, const string& type, const string& place, const string& status){
    return "MediaAccess/PostgreSQL/card/" + numberTag + "/" + level + "/" + type + "/" + place + "/" + status + "/";
}

static vector<string> cardParameters(Database& database, const MediaCard& card, const Account& account){
    string type = dictionaryId(database, "save_media_type.sql", "type", card.type, account.key);
    string place = dictionaryId(database, "save_storage_place.sql", "place", card.place, account.key);
    string status = dictionaryId(database, "save_media_status.sql", "status", card.status, account.key);

    auto tag = searchTag(card.number, account.key, "number");
    auto label = cardLabel(tag, card.level, type, place, status);

    return {tag, toHex(seal(card.number, account.key, label + "number")),
            toHex(seal(card.name, account.key, label + "name")),
            toHex(seal(card.date, account.key, label + "date")),
            card.level, type, place, status};
}

static MediaCard decodeCard(const vector<string>& row, const Account& account){
    enum Column{
        level, typeId, placeId, statusId, numberTag, numberCipher, nameCipher,
        typeTag, typeCipher, placeTag, placeCipher, dateCipher, statusTag, statusCipher
    };

    const auto& key = account.key;
    auto label = cardLabel(row[numberTag], row[level], row[typeId], row[placeId], row[statusId]);

    MediaCard card{
        unseal(fromHex(row[numberCipher]), key, label + "number"),
        unseal(fromHex(row[nameCipher]), key, label + "name"),
        unseal(fromHex(row[typeCipher]), key, dictionaryLabel("type", row[typeTag])),
        row[level],
        unseal(fromHex(row[placeCipher]), key, dictionaryLabel("place", row[placeTag])),
        unseal(fromHex(row[dateCipher]), key, label + "date"),
        unseal(fromHex(row[statusCipher]), key, dictionaryLabel("status", row[statusTag]))
    };

    checkCard(card);

    return card;
}

static vector<MediaCard> readCards(Database& database, const Account& account, bool snapshot, const string& numberTag = "", const string& typeTag = ""){
    auto rows = database.query("read_cards.sql", {snapshot ? "true" : "false", to_string(account.clearance), numberTag, typeTag});

    vector<MediaCard> cards;

    for (const auto& row : rows){
        cards.push_back(decodeCard(row, account));
    }

    return cards;
}

static void checkWrite(const MediaCard& card, const Account& account){
    checkCard(card);

    if (!canAccess(card, account.clearance)){
        throw InputError("Уровень карточки превышает допуск");
    }
}

void addCard(Database& database, const MediaCard& card, const Account& account){
    checkWrite(card, account);

    Transaction transaction(database);

    auto rows = database.query("insert_card.sql", cardParameters(database, card, account));

    if (rows.empty()){
        throw InputError("Этот номер уже используется");
    }

    transaction.commit();
}

void editCard(Database& database, const MediaCard& card, const Account& account){
    checkWrite(card, account);

    Transaction transaction(database);

    auto values = cardParameters(database, card, account);
    values.push_back(to_string(account.clearance));

    auto rows = database.query("update_card.sql", values);

    if (rows.empty()){
        throw InputError("Доступная запись не найдена");
    }

    transaction.commit();
}

void removeCard(Database& database, const string& number, const Account& account){
    auto rows = database.query("delete_card.sql", {searchTag(normalizeNumber(number), account.key, "number"), to_string(account.clearance)});

    if (rows.empty()){
        throw InputError("Доступная запись не найдена");
    }
}

vector<MediaCard> loadCards(Database& database, const Account& account){
    return readCards(database, account, false);
}

bool findCard(Database& database, const string& number, MediaCard& result, const Account& account){
    auto tag = searchTag(normalizeNumber(number), account.key, "number");
    auto cards = readCards(database, account, false, tag);

    if (cards.empty()){
        return false;
    }

    result = move(cards.front());

    return true;
}

size_t saveSelection(Database& database, const string& type, const Account& account){
    if (type.find_first_not_of(" \t\r\n") == string::npos){
        throw InputError("Укажите тип носителя");
    }

    auto cards = readCards(database, account, false, {}, searchTag(type, account.key, "type"));

    saveSelectionFile(cards, account);

    return cards.size();
}

vector<MediaCard> loadSelection(Database& database, const Account& account){
    if (auto cards = loadSelectionFile(account)){
        return move(*cards);
    }

    if (database.query("selection_exists.sql").empty()){
        throw InputError("Сначала сформируйте выборку");
    }

    return readCards(database, account, true);
}

}
