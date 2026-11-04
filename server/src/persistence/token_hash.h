#ifndef TOKEN_HASH_H
#define TOKEN_HASH_H

#include <cstdint>
#include <iomanip>
#include <sstream>
#include <string>

inline std::string compute_token_hash(const std::string& token) {
    uint64_t hash = 14695981039346656037ULL;
    for (char c: token) {
        hash ^= static_cast<uint64_t>(static_cast<unsigned char>(c));
        hash *= 1099511628211ULL;
    }
    std::ostringstream ss;
    ss << std::hex << std::setfill('0') << std::setw(16) << hash;
    return ss.str();
}

#endif  // TOKEN_HASH_H
