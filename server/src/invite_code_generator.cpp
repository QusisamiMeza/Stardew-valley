#include "invite_code_generator.h"

#include <cstddef>
#include <random>
#include <string>

InviteCodeGenerator::InviteCodeGenerator(): engine(std::random_device{}()) {}

std::string InviteCodeGenerator::generate() {
    std::uniform_int_distribution<std::size_t> distribution(0, alphabet.size() - 1);

    std::string code;
    code.reserve(code_length);
    for (std::size_t i = 0; i < code_length; ++i) {
        code.push_back(alphabet[distribution(engine)]);
    }
    return code;
}
