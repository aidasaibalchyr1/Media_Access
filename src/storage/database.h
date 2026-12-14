#ifndef DATABASE_H
#define DATABASE_H

#include <libpq-fe.h>
#include <memory>
#include <string>
#include <vector>

namespace media {

using namespace std;

using Rows = vector<vector<string>>;

class Database {
public:
    Database();
    Rows query(const char* queryFile, const vector<string>& parameters = {});

private:
    unique_ptr<PGconn, decltype(&PQfinish)> connection{nullptr, PQfinish};
};

class Transaction {
public:
    explicit Transaction(Database& database);
    ~Transaction();
    Transaction(const Transaction&) = delete;
    Transaction& operator=(const Transaction&) = delete;
    void commit();

private:
    Database& database;
    bool committed = false;
};

}

#endif
