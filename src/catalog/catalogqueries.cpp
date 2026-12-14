#include "catalogqueries.h"

namespace media{

using namespace std;

vector<MediaCard> filterByType(const vector<MediaCard>& cards, const string& type){
    vector<MediaCard> result;

    for (const MediaCard& card : cards){
        if (card.type == type){
            result.push_back(card);
        }
    }

    return result;
}

array<size_t, 3> countByLevel(const vector<MediaCard>& cards){
    array<size_t, 3> counts{};

    for (const MediaCard& card : cards){
        ++counts.at(card.level.at(0) - '0');
    }

    return counts;
}

}
