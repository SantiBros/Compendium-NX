#pragma once

#include <string>

#include "util.hpp"

namespace mm {

// SHA-256 as 64 lower-case hex characters (each release lists the app's). Throws if the file
// can't be read.
std::string sha256File(const fs::path& path);
std::string sha256String(const std::string& data);

}  // namespace mm
