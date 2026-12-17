// Example program using the argparse library.
//
// Build the library first, then compile this file against it (from the repo root):
//   make
//   g++ -std=c++20 -Iinclude examples/main.cpp libargparse.a -o example
//
// Run it:
//   ./example -name=alice -count=3 -scale=1e-3 -dry-run
//   ./example -h            (or -help: prints the arguments and their help strings)
#include <iostream>
#include <stdexcept>
#include <string>

#include "argparse.hpp"  // found because of -Iinclude


int main(int argc, char* argv[])
{
    parser parse;

    // the parsed values, filled in by parse_args below
    std::map<std::string, arg_value> args;

    // add_argument throws on a bad argument definition (invalid name, bool without
    // a default), and parse_args throws on bad command line input. both throw
    // std::invalid_argument, so one try/catch handles both.
    try {
        // no default: required on the command line as -name=<text>
        parse.add_argument({
            .name = "name",
            .help = "who to greet",
            .type = arg_type::String,
        });

        // has a default: optional, -count=<int> overrides it.
        // 1LL is a long long literal, to match the Int type in arg_value.
        parse.add_argument({
            .name = "count",
            .help = "how many times to greet",
            .type = arg_type::Int,
            .default_value = 1LL,
        });

        // floats accept normal and scientific notation, e.g. -scale=0.5 or -scale=5e-1
        parse.add_argument({
            .name = "scale",
            .help = "a scale factor",
            .type = arg_type::Float,
            .default_value = 1.0,
        });

        // bools need a default. passing -dry-run flips it to true.
        // the `_` in the name becomes `-` on the command line.
        parse.add_argument({
            .name = "dry_run",
            .help = "print what would happen without doing it",
            .type = arg_type::Bool,
            .default_value = false,
        });

        args = parse.parse_args(argc, argv);

    } catch (const std::invalid_argument& e) {
        std::cerr << "error: " << e.what() << "\n";
        return 1;
    }

    // each value comes back as an arg_value (a std::variant). std::get<type> takes
    // the value out, and the type must match the argument's arg_type:
    //   String -> std::string, Int -> long long, Float -> double, Bool -> bool
    // the map key is the argument's name, not its command line flag.
    std::string name = std::get<std::string>(args["name"]);
    long long count  = std::get<long long>(args["count"]);
    double scale     = std::get<double>(args["scale"]);
    bool dry_run     = std::get<bool>(args["dry_run"]);

    std::cout << "name:    " << name << "\n";
    std::cout << "count:   " << count << "\n";
    std::cout << "scale:   " << scale << "\n";
    std::cout << "dry_run: " << std::boolalpha << dry_run << "\n";  // boolalpha prints true/false instead of 1/0

    return 0;
}
