#include "secret.hpp"

#include <mbedtls/gcm.h>

#include <vector>

#include "mega.hpp"
#include "sha256.hpp"

namespace mm::secret {

namespace {
constexpr const char* kPrefix = "CS1.";
constexpr const char* kLabel = "Compendium-NX sealed secret v1\n";
}  // namespace

Key deriveKey(const std::string& material) {
    auto hex = sha256String(std::string(kLabel) + material);
    Key k{};
    for (size_t i = 0; i < 32; ++i) k[i] = uint8_t(std::stoi(hex.substr(i * 2, 2), nullptr, 16));
    return k;
}

std::string seal(const std::string& plain, const Key& key, const Nonce& nonce) {
    std::vector<uint8_t> out(12 + plain.size() + 16);
    std::copy(nonce.begin(), nonce.end(), out.begin());
    mbedtls_gcm_context g;
    mbedtls_gcm_init(&g);
    mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, key.data(), 256);
    int rc = mbedtls_gcm_crypt_and_tag(&g, MBEDTLS_GCM_ENCRYPT, plain.size(), nonce.data(), nonce.size(), nullptr, 0,
                                       reinterpret_cast<const unsigned char*>(plain.data()), out.data() + 12, 16,
                                       out.data() + 12 + plain.size());
    mbedtls_gcm_free(&g);
    if (rc != 0) return {};
    return kPrefix + mega::base64Encode(out);
}

std::optional<std::string> open(const std::string& sealed, const Key& key) {
    if (sealed.rfind(kPrefix, 0) != 0) return std::nullopt;
    auto b = mega::base64Decode(sealed.substr(4));
    if (b.size() < 12 + 16) return std::nullopt;
    const size_t n = b.size() - 12 - 16;
    std::string plain(n, '\0');
    mbedtls_gcm_context g;
    mbedtls_gcm_init(&g);
    mbedtls_gcm_setkey(&g, MBEDTLS_CIPHER_ID_AES, key.data(), 256);
    int rc = mbedtls_gcm_auth_decrypt(&g, n, b.data(), 12, nullptr, 0, b.data() + 12 + n, 16, b.data() + 12,
                                      reinterpret_cast<unsigned char*>(plain.data()));
    mbedtls_gcm_free(&g);
    if (rc != 0) return std::nullopt;
    return plain;
}

}  // namespace mm::secret
