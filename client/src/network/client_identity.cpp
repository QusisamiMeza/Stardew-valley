#include "client_identity.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>

std::string ClientIdentity::get_or_create_token() {
    std::filesystem::path dir;
    const char* home = std::getenv("HOME");
    if (home != nullptr) {
        dir = std::filesystem::path(home) / ".stardew_valley";
    } else {
        dir = std::filesystem::current_path() / ".stardew_valley";
    }

    std::filesystem::path token_file = dir / "identity.token";

    if (std::filesystem::exists(token_file)) {
        std::ifstream in(token_file);
        std::string token;
        if (in >> token && !token.empty()) {
            return token;
        }
    }

    std::error_code ec;
    std::filesystem::create_directories(dir, ec);

    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<uint64_t> dis;

    uint64_t p1 = dis(gen);
    uint64_t p2 = dis(gen);

    std::ostringstream ss;
    ss << std::hex << std::setfill('0') << std::setw(16) << p1 << std::setw(16) << p2;
    std::string token = ss.str();

    std::ofstream out(token_file);
    if (out.is_open()) {
        out << token << std::endl;
    }

    return token;
}
