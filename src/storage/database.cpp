#include "database.h"
#include "errors.h"
#include <QFile>
#include <cstdlib>
#include <fstream>
#include <utility>

namespace media{

static string readDatabasePassword(const char* path){
    if (!path){
        return {};
    }

    ifstream file(path);
    string password;

    if (!getline(file, password) || password.empty()){
        throw DataError("Не удалось прочитать файл пароля PostgreSQL");
    }

    return password;
}

Database::Database(){
    const char* path = getenv("MEDIAACCESS_DB_PASSWORD_FILE");
    string password = readDatabasePassword(path);

    const char* keys[] = {"application_name", "connect_timeout", "client_encoding", "password", nullptr};
    const char* values[] = {"MediaAccess", "5", "UTF8", path ? password.c_str() : nullptr, nullptr};

    connection.reset(PQconnectdbParams(keys, values, 0));

    if (!connection){
        throw DataError("Не удалось создать подключение к PostgreSQL");
    }

    if (PQstatus(connection.get()) != CONNECTION_OK){
        throw DataError("Не удалось подключиться к PostgreSQL. Проверьте запуск базы и настройки подключения.");
    }

    query("set_search_path.sql");
}

Rows Database::query(const char* queryFile, const vector<string>& parameters){
    QFile file(QStringLiteral(":/sql/") + QString::fromLatin1(queryFile));

    if (!file.open(QIODevice::ReadOnly)){
        throw DataError("Не удалось открыть SQL-запрос: " + string(queryFile));
    }

    const auto sql = file.readAll();

    if (file.error() != QFileDevice::NoError || sql.isEmpty()){
        throw DataError("Не удалось прочитать SQL-запрос: " + string(queryFile));
    }

    vector<const char*> values;

    for (const string& value : parameters){
        values.push_back(value.c_str());
    }

    unique_ptr<PGresult, decltype(&PQclear)> result(PQexecParams(connection.get(), sql.constData(), static_cast<int>(values.size()), nullptr, values.data(), nullptr, nullptr, 0), PQclear);

    if (!result){
        throw DataError("Соединение с PostgreSQL прервано");
    }

    auto status = PQresultStatus(result.get());

    if (status != PGRES_COMMAND_OK && status != PGRES_TUPLES_OK){
        const char* state = PQresultErrorField(result.get(), PG_DIAG_SQLSTATE);

        if (state && string(state) == "42P01"){
            throw DataError("Схема MediaAccess не установлена. Выполните db/schema.sql");
        }

        throw DataError("Ошибка запроса PostgreSQL. Операция не выполнена.");
    }

    Rows rows;

    for (int row = 0; row < PQntuples(result.get()); ++row){
        vector<string> fields;

        for (int column = 0; column < PQnfields(result.get()); ++column){
            fields.emplace_back(PQgetvalue(result.get(), row, column), PQgetlength(result.get(), row, column));
        }

        rows.push_back(move(fields));
    }

    return rows;
}

Transaction::Transaction(Database& db) : database(db){
    database.query("begin.sql");
}

Transaction::~Transaction(){
    if (committed){
        return;
    }

    try{
        database.query("rollback.sql");
    }
    catch (const exception&){
    }
}

void Transaction::commit(){
    database.query("commit.sql");
    committed = true;
}

}
