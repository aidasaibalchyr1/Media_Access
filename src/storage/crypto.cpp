#include "crypto.h"
#include "errors.h"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/hmac.h>
#include <memory>

namespace media{

using namespace std;

static constexpr size_t maxDataSize = 32 * 1024 * 1024;

static void checkCrypto(int result){
    if (result != 1){
        throw DataError("Ошибка криптографической операции");
    }
}

string randomBytes(int length){
    string bytes(length, '\0');
    checkCrypto(RAND_bytes(reinterpret_cast<unsigned char*>(bytes.data()), length));

    return bytes;
}

string passwordMaterial(const string& password, const string& salt){
    string result(64, '\0');

    checkCrypto(PKCS5_PBKDF2_HMAC(password.data(), password.size(), reinterpret_cast<const unsigned char*>(salt.data()), salt.size(), 600000, EVP_sha256(), result.size(), reinterpret_cast<unsigned char*>(result.data())));

    return result;
}

string seal(const string& data, const string& key, const string& label){
    if (key.size() != 32 || data.size() > maxDataSize - 64){
        throw DataError("Неверный ключ или слишком большой блок данных");
    }

    auto nonce = randomBytes(12);
    unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> cipher(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);

    if (!cipher){
        throw DataError("Не удалось подготовить шифрование");
    }

    checkCrypto(EVP_EncryptInit_ex(cipher.get(), EVP_aes_256_gcm(), nullptr, reinterpret_cast<const unsigned char*>(key.data()), reinterpret_cast<const unsigned char*>(nonce.data())));

    int length = 0;

    checkCrypto(EVP_EncryptUpdate(cipher.get(), nullptr, &length, reinterpret_cast<const unsigned char*>(label.data()), label.size()));

    string encrypted(data.size() + 16, '\0');
    auto* output = reinterpret_cast<unsigned char*>(encrypted.data());

    checkCrypto(EVP_EncryptUpdate(cipher.get(), output, &length, reinterpret_cast<const unsigned char*>(data.data()), data.size()));

    int last = 0;

    checkCrypto(EVP_EncryptFinal_ex(cipher.get(), output + length, &last));

    encrypted.resize(length + last);
    string tag(16, '\0');

    checkCrypto(EVP_CIPHER_CTX_ctrl(cipher.get(), EVP_CTRL_AEAD_GET_TAG, 16, tag.data()));

    return nonce + encrypted + tag;
}

string unseal(const string& data, const string& key, const string& label){
    if (key.size() != 32 || data.size() < 28 || data.size() > maxDataSize){
        throw DataError("Неверный ключ или формат данных");
    }

    unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)> cipher(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);

    if (!cipher){
        throw DataError("Не удалось подготовить расшифрование");
    }

    const auto* input = reinterpret_cast<const unsigned char*>(data.data());

    checkCrypto(EVP_DecryptInit_ex(cipher.get(), EVP_aes_256_gcm(), nullptr, reinterpret_cast<const unsigned char*>(key.data()), input));

    int length = 0;

    checkCrypto(EVP_DecryptUpdate(cipher.get(), nullptr, &length, reinterpret_cast<const unsigned char*>(label.data()), label.size()));

    string plain(data.size(), '\0');
    auto* output = reinterpret_cast<unsigned char*>(plain.data());

    checkCrypto(EVP_DecryptUpdate(cipher.get(), output, &length, input + 12, data.size() - 28));

    auto tag = data.substr(data.size() - 16);

    checkCrypto(EVP_CIPHER_CTX_ctrl(cipher.get(), EVP_CTRL_AEAD_SET_TAG, 16, tag.data()));

    int last = 0;

    if (EVP_DecryptFinal_ex(cipher.get(), output + length, &last) != 1){
        throw DataError("Данные повреждены или зашифрован другим ключом");
    }

    plain.resize(length + last);

    return plain;
}

string toHex(const string& data){
    const char digits[] = "0123456789abcdef";
    string hex;

    for (unsigned char byte : data){
        hex += digits[byte >> 4];
        hex += digits[byte & 15];
    }

    return hex;
}

static unsigned hexDigit(char digit){
    if (digit >= '0' && digit <= '9'){
        return digit - '0';
    }

    if (digit >= 'a' && digit <= 'f'){
        return digit - 'a' + 10;
    }

    throw DataError("Некорректный формат данных PostgreSQL");
}

string fromHex(const string& hex){
    if (hex.size() % 2 != 0){
        throw DataError("Некорректный формат данных PostgreSQL");
    }

    string data;

    for (size_t i = 0; i < hex.size(); i += 2){
        data += static_cast<char>(hexDigit(hex[i]) * 16 + hexDigit(hex[i + 1]));
    }

    return data;
}

string searchTag(const string& value, const string& key, const string& field){
    const string label = "MediaAccess/PostgreSQL/search";
    unsigned char searchKey[32];
    unsigned char result[32];

    if (!HMAC(EVP_sha256(), key.data(), key.size(), reinterpret_cast<const unsigned char*>(label.data()), label.size(), searchKey, nullptr)){
        throw DataError("Не удалось получить ключ поиска");
    }

    string input = field + '\0' + value;

    auto* tag = HMAC(EVP_sha256(), searchKey, sizeof(searchKey), reinterpret_cast<const unsigned char*>(input.data()), input.size(), result, nullptr);

    OPENSSL_cleanse(searchKey, sizeof(searchKey));

    if (!tag){
        throw DataError("Не удалось вычислить код поиска");
    }

    return toHex(string(reinterpret_cast<const char*>(result), sizeof(result)));
}

}
