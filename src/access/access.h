#ifndef ACCESS_H
#define ACCESS_H

#include "mediacard.h"

namespace media {

bool canAccess(const MediaCard& card, int clearance);

}

#endif
