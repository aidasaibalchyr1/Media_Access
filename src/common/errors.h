#ifndef ERRORS_H
#define ERRORS_H

#include <stdexcept>

namespace media {

using namespace std;

struct InputError : runtime_error {
    using runtime_error::runtime_error;
};

struct DataError : runtime_error {
    using runtime_error::runtime_error;
};

}

#endif
