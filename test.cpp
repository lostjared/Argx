#include "argx.hpp"

#include <cstddef>
#include <cstdlib>
#include <generator>
#include <initializer_list>
#include <iostream>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace {
using arg::ArgType;

struct ExpectedArgument {
    int letter;
    std::string_view name;
    std::string_view value;
    ArgType type;
};

arg::Argz<> make_parser(std::initializer_list<std::string> arguments) {
    std::string program = "argx_tests";
    std::vector<std::string> tokens(arguments);
    std::vector<char *> argv{program.data()};
    for (auto &token : tokens) {
        argv.push_back(token.data());
    }
    argv.push_back(nullptr);

    arg::Argz parser(static_cast<int>(argv.size() - 1), argv.data());
    parser.addFlag('c', "c input")
        .addFlagValue('i', "input")
        .addFlagValue('i', "input", "input value")
        .addFlagValue('o', "output")
        .addFlagValue('o', "output", "output value");
    return parser;
}

std::generator<arg::Argument<>> collect_args(arg::Argz<> &parser) {
    arg::Argument argument;
    while (parser >> argument) {
        co_yield argument;
    }
}

bool test_arguments(std::string_view name, std::initializer_list<std::string> tokens,
                    std::initializer_list<ExpectedArgument> expected) {
    auto parser = make_parser(tokens);
    try {
        const auto actual = collect_args(parser) | std::ranges::to<std::vector>();
        if (actual.size() != expected.size()) {
            std::cerr << name << ": expected " << expected.size()
                      << " arguments, got " << actual.size() << '\n';
            return false;
        }

        std::size_t index = 0;
        for (const auto &want : expected) {
            const auto &got = actual[index];
            if (got.arg_letter != want.letter || got.arg_name != want.name ||
                got.arg_value != want.value || got.arg_type != want.type) {
                std::cerr << name << ": argument " << index + 1
                          << " expected {" << want.letter << ", '" << want.name << "', '"
                          << want.value << "', " << static_cast<int>(want.type) << "}, got {"
                          << got.arg_letter << ", '" << got.arg_name << "', '" << got.arg_value
                          << "', " << static_cast<int>(got.arg_type) << "}\n";
                return false;
            }
            ++index;
        }
    } catch (const arg::ArgException<std::string> &error) {
        std::cerr << name << ": unexpected parser error: " << error.text() << '\n';
        return false;
    }
    return true;
}

bool test_error(std::string_view name, std::initializer_list<std::string> tokens,
                std::string_view expected) {
    auto parser = make_parser(tokens);
    try {
        (void)(collect_args(parser) | std::ranges::to<std::vector>());
    } catch (const arg::ArgException<std::string> &error) {
        if (error.text() == expected) {
            return true;
        }
        std::cerr << name << ": expected '" << expected << "', got '" << error.text() << "'\n";
        return false;
    }
    std::cerr << name << ": expected a parser error\n";
    return false;
}
} // namespace

int main() {
    bool passed = true;
    passed &= test_arguments("empty command line", {}, {});
    passed &= test_arguments("short options", {"-i", "input.txt", "-c", "-o", "output.txt"},
                             {{'i', "i", "input.txt", ArgType::ARG_SINGLE_VALUE},
                              {'c', "c", "", ArgType::ARG_SINGLE},
                              {'o', "o", "output.txt", ArgType::ARG_SINGLE_VALUE}});
    passed &= test_arguments("long options", {"--output=output.txt", "--input", "input file.txt"},
                             {{'o', "output", "output.txt", ArgType::ARG_DOUBLE_VALUE},
                              {'i', "input", "input file.txt", ArgType::ARG_DOUBLE_VALUE}});
    passed &= test_arguments("grouped short options", {"-ciinput.txt", "--output", "output.txt"},
                             {{'c', "c", "", ArgType::ARG_SINGLE},
                              {'i', "i", "input.txt", ArgType::ARG_SINGLE_VALUE},
                              {'o', "output", "output.txt", ArgType::ARG_DOUBLE_VALUE}});
    passed &= test_arguments("end of options", {"-c", "--", "--output"},
                             {{'c', "c", "", ArgType::ARG_SINGLE},
                              {0, "--output", "--output", ArgType::ARG_NONE}});
    passed &= test_error("missing short value", {"-c", "-i"}, "Expected Value");
    passed &= test_error("missing long value", {"--output", "-c"}, "Expected Value");
    passed &= test_error("empty inline value", {"--input="}, "Expected Value");
    passed &= test_error("unknown option", {"--unknown"}, "Error argument: --unknown switch not found");
    return passed ? EXIT_SUCCESS : EXIT_FAILURE;
}
