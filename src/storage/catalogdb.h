#ifndef CATALOGDB_H
#define CATALOGDB_H

#include "account.h"
#include "mediacard.h"
#include <vector>

namespace media {

void addCard(Database& database, const MediaCard& card, const Account& account);
void editCard(Database& database, const MediaCard& card, const Account& account);
void removeCard(Database& database, const string& number, const Account& account);
vector<MediaCard> loadCards(Database& database, const Account& account);
bool findCard(Database& database, const string& number, MediaCard& result, const Account& account);
size_t saveSelection(Database& database, const string& type, const Account& account);
vector<MediaCard> loadSelection(Database& database, const Account& account);

}

#endif
