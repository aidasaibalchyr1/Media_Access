#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <string>

namespace media {

using namespace std;

class Database;

struct Account {
    int clearance;
    string key;
    string login;
};

bool hasAccount(Database& database);
void createAccount(Database& database, const string& login, const string& password, int clearance);
void addAccount(Database& database, const Account& current, const string& login, const string& password, int clearance);
Account signIn(Database& database, const string& login, const string& password);

}

#endif
