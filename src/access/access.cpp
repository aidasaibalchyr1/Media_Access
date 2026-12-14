#include "access.h"

namespace media {

using namespace std;

bool canAccess(const MediaCard& card, int clearance) {
    return card.level.size() == 1 && card.level[0] >= '0' && card.level[0] <= '2' && card.level[0] - '0' <= clearance;
}

}
