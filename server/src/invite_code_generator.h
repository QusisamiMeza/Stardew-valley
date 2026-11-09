#ifndef INVITE_CODE_GENERATOR_H
#define INVITE_CODE_GENERATOR_H

#include <cstddef>
#include <random>
#include <string>

class InviteCodeGenerator {
public:
    InviteCodeGenerator();

    std::string generate();

    InviteCodeGenerator(const InviteCodeGenerator&) = delete;
    InviteCodeGenerator& operator=(const InviteCodeGenerator&) = delete;

private:
    std::mt19937 engine;
    const std::string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    const std::size_t code_length = 6;
};

#endif  // INVITE_CODE_GENERATOR_H
