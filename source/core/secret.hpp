#pragma once
// Small secrets the app keeps on the SD card (the MEGA folder link), encrypted so that the file alone, copied off
// the card, shared with a log or a backup, or read by another program, doesn't give them away.
//
// AES-256-GCM (mbedtls) with a key made from the console's own serial number and a random value kept next to
// the app's data ("SHA-256 of both"): the sealed text only opens on the console that wrote it. The format is
// "CS1." + base64url(12-byte nonce + ciphertext + 16-byte tag).

#include <array>
#include <cstdint>
#include <optional>
#include <string>

namespace mm::secret {

using Key = std::array<uint8_t, 32>;
using Nonce = std::array<uint8_t, 12>;

// SHA-256 over a label and the material (the console's serial, the random value).
Key deriveKey(const std::string& material);

// `nonce` must never repeat for the same key: give it fresh random bytes every time.
std::string seal(const std::string& plain, const Key& key, const Nonce& nonce);
// Nothing if it was sealed with another key, or changed.
std::optional<std::string> open(const std::string& sealed, const Key& key);

}  // namespace mm::secret
