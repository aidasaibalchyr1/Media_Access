#include "mediacard.h"
#include <algorithm>
#include "errors.h"

namespace media{

using namespace std;

string normalizeNumber(string number){
    size_t first = number.find_first_not_of(" \t\r\n");

    if (first == string::npos){
        return "";
    }

    number = number.substr(first, number.find_last_not_of(" \t\r\n") - first + 1);

    if (number[0] == 'h'){
        number[0] = 'H';
    }

    if (number.rfind(u8"н", 0) == 0){
        number.replace(0, 2, u8"Н");
    }

    if (number[0] == 'H'){
        number.replace(0, 1, u8"Н");
    }

    return number;
}

static bool isDigit(char ch){
    return ch >= '0' && ch <= '9';
}

static bool validDate(const string& date){
    if (date.size() != 10 || date[4] != '-' || date[7] != '-'){
        return false;
    }

    for (size_t i = 0; i < date.size(); ++i){
        if (i != 4 && i != 7 && !isDigit(date[i])){
            return false;
        }
    }

    int year = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day = stoi(date.substr(8, 2));

    if (year == 0 || month < 1 || month > 12){
        return false;
    }

    int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)){
        days[1] = 29;
    }

    return day >= 1 && day <= days[month - 1];
}

static void checkTextField(const string& value, const string& field){
    if (value.find_first_not_of(" \t\r\n") == string::npos){
        throw InputError("Заполните поле «" + field + "»");
    }

    if (value.size() > 255){
        throw InputError("Сократите значение в поле «" + field + "»");
    }
}

void checkCard(const MediaCard& card){
    if (card.number.size() < 4 || card.number.rfind(u8"Н-", 0) != 0 || !all_of(card.number.begin() + 3, card.number.end(), isDigit)){
        throw InputError("Введите номер в формате Н-001");
    }

    if (card.level != "0" && card.level != "1" && card.level != "2"){
        throw InputError("Уровень должен быть 0, 1 или 2");
    }

    if (!validDate(card.date)){
        throw InputError("Введите корректную дату ГГГГ-ММ-ДД");
    }

    checkTextField(card.number, "Инвентарный номер");
    checkTextField(card.name, "Наименование");
    checkTextField(card.type, "Тип");
    checkTextField(card.place, "Место хранения");
    checkTextField(card.status, "Статус");
}

}
