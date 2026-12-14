#ifndef MEDIACARD_H
#define MEDIACARD_H

#include <string>

namespace media {

using namespace std;

struct MediaCard {
    string number;
    string name;
    string type;
    string level;
    string place;
    string date;
    string status;
};

string normalizeNumber(string number);
void checkCard(const MediaCard& card);

}

#endif
