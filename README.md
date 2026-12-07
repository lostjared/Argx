# Argx

Argx is a header-only C++23 command-line argument parser. It supports short options such as `-i`, long options such as `--input`, switches such as `-c`, and positional arguments.

## Quick start

Copy [`argx.hpp`](argx.hpp) into your project and include it with `#include "argx.hpp"`. Compile your program as C++23. The example below uses `std::generator`, `std::ranges::to`, and `std::println`, so running it also requires a standard library that provides those features.

Build [`main.cpp`](main.cpp) from the repository root.

```sh
mkdir -p build
c++ -std=c++23 main.cpp -o build/argx_example
./build/argx_example -i input.txt --output=output.txt -c
```

```text
input: input.txt
output: output.txt
c switch
```

## Register and read arguments

Construct an `arg::Argz` parser from `argc` and `argv`, then register the options your program accepts. The registration methods return the parser by reference, so you can chain them.

| Registration | Command-line form |
| --- | --- |
| `addFlag('c', "Enable c")` | `-c` |
| `addFlag('v', "verbose", "Enable verbose output")` | `--verbose` |
| `addFlagValue('i', "Input file")` | `-i input.txt` or `-iinput.txt` |
| `addFlagValue('i', "input", "Input file")` | `--input input.txt` or `--input=input.txt` |

Use the same option code for short and long forms that should perform the same action. In the example, both `-i` and `--input` produce the code `'i'`. Short options can be grouped, with a value-taking option last in the group. For example, `-ci input.txt` is equivalent to `-c -i input.txt`.

Extract arguments in command-line order with `while (parser >> argument)`. Each `arg::Argument` contains `arg_letter` for the registered option code, `arg_name` for the option name, `arg_value` for its value, and `arg_type` for its kind. A positional argument has type `arg::ArgType::ARG_NONE` and its text in `arg_value`. Use `--` to treat all subsequent tokens as positional arguments, including tokens that start with a dash.

Unknown options and missing values throw `arg::ArgException<std::string>` when using the default string type. Call `text()` on the exception to get the error message. Call `parser.help(std::cout)` to print the registered options and their descriptions.

## Full example

[`main.cpp`](main.cpp) uses a generator to yield each extracted argument, collects the results into a vector, and dispatches on the registered option codes.

```cpp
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
```

## Use the installed CMake package

From the repository root, configure with tests disabled and install to a local prefix.

```sh
cmake -S . -B build -DBUILD_TESTING=OFF
cmake --install build --prefix "$PWD/build/install"
```

Use `#include <Argx/argx.hpp>` in your application and link the exported interface target in your project's `CMakeLists.txt`.

```cmake
find_package(Argx CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE Argx::argx)
```

Here, `my_app` is your existing executable or library target. Add the installation prefix to `CMAKE_PREFIX_PATH` when configuring your project if CMake needs help locating Argx.

## Run the tests

```sh
cmake -S . -B build-tests -DBUILD_TESTING=ON
cmake --build build-tests
(cd build-tests && ctest --output-on-failure)
```

## License

Argx is available under the [MIT License](LICENSE).
