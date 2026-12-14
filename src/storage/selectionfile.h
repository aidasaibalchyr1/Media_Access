#ifndef SELECTIONFILE_H
#define SELECTIONFILE_H

#include "account.h"
#include "mediacard.h"
#include <optional>
#include <vector>
#include <QDir>

namespace media {

QDir dataDirectory();
void saveSelectionFile(const vector<MediaCard>& cards, const Account& account);
optional<vector<MediaCard>> loadSelectionFile(const Account& account);

}

#endif
