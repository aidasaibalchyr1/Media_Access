#ifndef CATALOGQUERIES_H
#define CATALOGQUERIES_H

#include "mediacard.h"
#include <array>
#include <vector>

namespace media {

vector<MediaCard> filterByType(const vector<MediaCard>& cards, const string& type);
array<size_t, 3> countByLevel(const vector<MediaCard>& cards);

}

#endif
