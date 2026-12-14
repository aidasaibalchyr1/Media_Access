#ifndef MEDIAACCESS_CRYPTO_H
#define MEDIAACCESS_CRYPTO_H

#include <string>

namespace media {

using namespace std;

string randomBytes(int length);
string passwordMaterial(const string& password, const string& salt);
string seal(const string& data, const string& key, const string& label);
string unseal(const string& data, const string& key, const string& label);
string toHex(const string& data);
string fromHex(const string& hex);
string searchTag(const string& value, const string& key, const string& field);

}

#endif
