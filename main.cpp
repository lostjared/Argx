#include "argx.hpp"
#include <concepts>
#include <cstdlib>
#include <generator>
#include <iostream>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

template <typename T>
concept ArgString = std::convertible_to<T, std::string_view>;

template <ArgString StringValue> std::generator<arg::Argument<StringValue>> collect_args(arg::Argz<StringValue> &input) {
    arg::Argument<StringValue> a;
    while (input >> a) {
        co_yield a;
    }
}

int main(int argc, char **argv) {
    enum { ARG_INPUT = 'i', ARG_OUTPUT = 'o', ARG_FLAG = 'f', ARG_C = 'c' };
    arg::Argz parser(argc, argv);
    parser.addFlag(ARG_C, "c input")
	    .addFlagValue(ARG_INPUT, "input")
	    .addFlagValue(ARG_INPUT, "input", "input value")
	    .addFlagValue(ARG_OUTPUT, "output")
	    .addFlagValue(ARG_OUTPUT, "output", "output value");

    try {
        auto arguments = collect_args(parser) | std::ranges::to<std::vector>();
        for (const auto &a : arguments) {
            switch (a.arg_letter) {
            case 'i':
                std::println("input: {}", a.arg_value);
                break;
            case 'o':
                std::println("output: {}", a.arg_value);
                break;
            case 'c':
                std::println("c switch");
                break;
            }
        }

    } catch (const arg::ArgException<std::string> &e) {
        std::println(stderr, "Argument: {}", e.text());
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
