#include "account.h"
#include "crypto.h"
#include "database.h"
#include "errors.h"
#include <openssl/crypto.h>
#include <openssl/sha.h>

namespace media{

static constexpr size_t minPasswordLength = 12;
static constexpr size_t maxPasswordLength = 256;
static constexpr size_t maxPasswordBytes = maxPasswordLength * 4;

static size_t passwordLength(const string& password){
    size_t length = 0;

    for (unsigned char byte : password){
        if ((byte & 0xC0) != 0x80){
            ++length;
        }
    }

    return length;
}

static string loginTag(const string& login){
    unsigned char digest[SHA256_DIGEST_LENGTH];

    if (!SHA256(reinterpret_cast<const unsigned char*>(login.data()), login.size(), digest)){
        throw DataError("Не удалось обработать логин");
    }

    return toHex(string(reinterpret_cast<const char*>(digest), sizeof(digest)));
}

static string accountLabel(const string& salt, const string& verifier){
    return "MediaAccess/PostgreSQL/account" + salt + verifier;
}

static string newAccountLabel(const string& salt, const string& verifier, const string& tag){
    return "MediaAccess/PostgreSQL/account/2/" + tag + salt + verifier;
}

static void checkAccountInput(const string& login, const string& password, int clearance){
    if (login.empty() || login.size() > 64 || login.find_first_of(" \t\r\n") != string::npos){
        throw InputError("Введите логин без пробелов, до 64 байт");
    }

    size_t length = passwordLength(password);

    if (password.size() > maxPasswordBytes || length < minPasswordLength || length > maxPasswordLength){
        throw InputError("Пароль должен содержать от 12 до 256 символов");
    }

    if (clearance < 0 || clearance > 2){
        throw InputError("Выберите допуск от 0 до 2");
    }
}

static vector<string> accountParameters(const string& login, const string& password, int clearance, const string& key){
    string salt = randomBytes(16);
    string material = passwordMaterial(password, salt);
    string verifier = material.substr(0, 32);
    string tag = loginTag(login);
    string payload = static_cast<char>('0' + clearance) + key + login;
    string encrypted = seal(payload, material.substr(32), newAccountLabel(salt, verifier, tag));

    return {tag, toHex(salt), toHex(verifier), toHex(encrypted)};
}

bool hasAccount(Database& database){
    return !database.query("account_exists.sql").empty();
}

void createAccount(Database& database, const string& login, const string& password, int clearance){
    checkAccountInput(login, password, clearance);

    auto values = accountParameters(login, password, clearance, randomBytes(32));
    values.push_back("true");

    if (database.query("create_account.sql", values).empty()){
        throw InputError("Учётная запись уже настроена");
    }
}

void addAccount(Database& database, const Account& current, const string& login, const string& password, int clearance){
    if (current.clearance != 2 || current.key.size() != 32){
        throw InputError("Добавлять аккаунты может только пользователь с допуском 2");
    }

    checkAccountInput(login, password, clearance);

    auto values = accountParameters(login, password, clearance, current.key);
    values.push_back("false");

    if (database.query("create_account.sql", values).empty()){
        throw InputError("Логин уже используется. Если выполнялось добавление, повторите попытку");
    }
}

Account signIn(Database& database, const string& login, const string& password){
    if (login.empty() || login.size() > 64 || password.size() > maxPasswordBytes){
        throw InputError("Неверный логин или пароль");
    }

    string tag = loginTag(login);
    auto rows = database.query("read_account.sql", {tag});

    if (rows.empty()){
        throw InputError("Неверный логин или пароль");
    }

    const auto& row = rows.front();
    string salt = fromHex(row[1]);
    string verifier = fromHex(row[2]);

    if (salt.size() != 16 || verifier.size() != 32){
        throw DataError("Учётная запись повреждена");
    }

    string material = passwordMaterial(password, salt);

    if (CRYPTO_memcmp(material.data(), verifier.data(), verifier.size()) != 0){
        throw InputError("Неверный логин или пароль");
    }

    bool legacy = row[4] == "t";
    string wrap = material.substr(32);
    string label = legacy ? accountLabel(salt, verifier) : newAccountLabel(salt, verifier, tag);
    string payload = unseal(fromHex(row[3]), wrap, label);
    size_t loginStart = legacy ? 1 : 33;

    if (payload.size() <= loginStart || payload[0] < '0' || payload[0] > '2'){
        throw DataError("Учётная запись повреждена");
    }

    if (payload.substr(loginStart) != login){
        throw InputError("Неверный логин или пароль");
    }

    int clearance = payload[0] - '0';
    string key = legacy ? wrap : payload.substr(1, 32);

    if (legacy){
        auto values = accountParameters(login, password, clearance, key);
        values.push_back(row[0]);

        if (database.query("upgrade_account.sql", values).empty()){
            throw InputError("Учётная запись обновилась. Повторите вход");
        }
    }

    return {clearance, key, login};
}

}
