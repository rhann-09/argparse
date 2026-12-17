// Function bodies for the parser class declared in include/argparse.hpp.
//
// Each function is written as `parser::function_name`, which tells the compiler
// it belongs to the parser class (and can use its private members).
#include "argparse.hpp"

#include <algorithm>
#include <cstdlib>   // std::exit
#include <iostream>  // std::cout
#include <sstream>   // std::ostringstream
#include <stdexcept>


// constants. `static` keeps them private to this file, so they don't
// clash with anything in files that include argparse.hpp.

/// @brief characters allowed in an argument name
static const std::string valid_chars = "abcdefghijklmnopqrstuvwxyz0123456789_";


std::vector<std::string> parser::in_args_to_str_vec(int argc, char* argv[]) {
    std::vector<std::string> str(argv + 1, argv + argc);
    return str;
}

bool parser::is_valid_name(const std::string& name) {
    return !name.empty() && name.find_first_not_of(valid_chars) == std::string::npos;
}

std::string parser::to_flag(const std::string& name) {
    std::string flag = "-" + name;
    std::replace(flag.begin(), flag.end(), '_', '-');
    return flag;
}

arg_value parser::convert_value(const argument& arg, const std::string& text) {
    // String: any text is fine, no conversion needed
    if (arg.type == arg_type::String) {
        return text;
    }

    // Int and Float: stoll / stod throw an exception if the text isn't a number.
    // `used` is set to how many characters they read, so "12abc" (used = 2)
    // is rejected too instead of silently becoming 12.
    std::size_t used = 0;
    try {
        if (arg.type == arg_type::Int) {
            long long number = std::stoll(text, &used);
            if (used == text.size()) {
                return number;
            }
        } else {
            // stod reads normal and scientific notation, e.g. "0.001" and "1e-3"
            double number = std::stod(text, &used);
            if (used == text.size()) {
                return number;
            }
        }
    } catch (const std::exception&) {
        // not a number, or too big to fit. handled by the throw below
    }
    throw std::invalid_argument(to_flag(arg.name) + ": invalid value: " + text);
}

std::string parser::type_hint(arg_type type) {
    if (type == arg_type::String) {
        return "<text>";
    }
    if (type == arg_type::Int) {
        return "<int>";
    }
    if (type == arg_type::Float) {
        return "<float>";
    }
    return "";  // Bool
}

std::string parser::value_to_string(const arg_value& value) {
    // holds_alternative checks which type the variant currently holds
    if (std::holds_alternative<std::string>(value)) {
        return "\"" + std::get<std::string>(value) + "\"";
    }
    if (std::holds_alternative<long long>(value)) {
        return std::to_string(std::get<long long>(value));
    }
    if (std::holds_alternative<double>(value)) {
        // ostringstream prints doubles the way std::cout does: 1 and 0.001, not
        // the 1.000000 and 0.001000 that std::to_string gives
        std::ostringstream text;
        text << std::get<double>(value);
        return text.str();
    }
    return std::get<bool>(value) ? "true" : "false";
}

std::string parser::help_text(const std::string& prog) {
    // program name without its folder, e.g. "./bin/example" -> "example"
    std::string name = prog.substr(prog.find_last_of('/') + 1);

    // first column of each line: the flag as typed, e.g. "-count=<int>" or "-dry-run"
    std::vector<std::string> flags;
    for (const argument& arg : arg_list) {
        std::string hint = type_hint(arg.type);
        flags.push_back(to_flag(arg.name) + (hint.empty() ? "" : "=" + hint));
    }
    const std::string help_flag = "-h, -help";

    // width of the first column, so the help strings line up
    std::size_t width = help_flag.size();
    for (const std::string& flag : flags) {
        width = std::max(width, flag.size());
    }

    // usage line: required arguments as they are, optional ones in [brackets]
    std::string text = "usage: " + name;
    for (std::size_t i = 0; i < arg_list.size(); i++) {
        bool required = !arg_list[i].default_value.has_value();
        text += required ? " " + flags[i] : " [" + flags[i] + "]";
    }
    text += "\n\narguments:\n";

    // one line per argument: flag, help string, then (required) or (default: ...)
    for (std::size_t i = 0; i < arg_list.size(); i++) {
        const argument& arg = arg_list[i];
        std::string note = arg.default_value ? "(default: " + value_to_string(*arg.default_value) + ")"
                                             : "(required)";
        text += "  " + flags[i] + std::string(width - flags[i].size() + 2, ' ') +
                arg.help + " " + note + "\n";
    }
    text += "  " + help_flag + std::string(width - help_flag.size() + 2, ' ') +
            "show this help and exit\n";
    return text;
}

std::map<std::string, arg_value> parser::parse_args(int argc, char* argv[]) {

    if (num_args == 0) {
        throw std::invalid_argument("No arguments specified ");
    }

    char separator = '=';  // "" is a string '' is a char

    // convert char array to vector of strings
    std::vector<std::string> args = in_args_to_str_vec(argc, argv);

    // help: "-h" or "-help" as the only flag prints the help and ends the
    // program, like Python's argparse. 0 is the "success" exit status.
    if (args.size() == 1 && (args[0] == "-h" || args[0] == "-help")) {
        std::cout << help_text(argv[0]);
        std::exit(0);
    }

    // the shell splits the command line on spaces, so each token is one argument,
    // e.g. "-arg1=hello" or "-arg4". tokens can be in any order because each
    // one is matched to its argument by flag below.
    for (const std::string& token : args) {

        // split at the first '=': "-arg2=5" -> flag "-arg2".
        // a bool flag like "-arg4" has no '=', so pos is npos and
        // substr(0, npos) gives the whole token.
        auto pos = token.find(separator);  // not int, is size_t
        std::string flag = token.substr(0, pos);

        // the help flag only works on its own (handled above)
        if (flag == "-h" || flag == "-help") {
            throw std::invalid_argument(flag + ": use -h or -help on its own to show the help");
        }

        // find the argument with this flag. `argument&` so setting arg.value
        // changes the argument stored in arg_list, not a copy.
        bool matched = false;
        for (argument& arg : arg_list) {
            if (to_flag(arg.name) == flag) {
                matched = true;

                if (arg.type == arg_type::Bool) {
                    // bool: must be "-name" on its own, and gives the opposite of the default
                    if (pos != std::string::npos) {
                        throw std::invalid_argument(flag + ": bool flags take no value");
                    }
                    arg.value = !std::get<bool>(*arg.default_value);
                } else {
                    // everything else: must be "-name=value", value is type checked
                    if (pos == std::string::npos) {
                        throw std::invalid_argument(flag + ": expected " + flag + "=<value>");
                    }
                    arg.value = convert_value(arg, token.substr(pos + 1));
                }
            }
        }
        if (!matched) {
            throw std::invalid_argument("unknown argument: " + flag);
        }
    }

    // every argument needs a value by now, either from the command line or its default
    std::map<std::string, arg_value> result;
    for (const argument& arg : arg_list) {
        if (!arg.value) {
            throw std::invalid_argument("missing required argument: " + to_flag(arg.name) + "=<value>");
        }
        result[arg.name] = *arg.value;
    }
    return result;
}

void parser::add_argument(argument arg) {

    const std::string& name = arg.name;

    // check if the argument name exists in the vector of names already
    bool name_exists = (std::find(arg_names.begin(), arg_names.end(), name) != arg_names.end());
    // throw if name exists in parser
    if (name_exists) {
        throw std::invalid_argument("arg.name already exists in parser");
    }

    // check if the name contains only valid characters
    if (!is_valid_name(name)) {
        throw std::invalid_argument("invalid argument name: " + name);
    }

    // `h` and `help` would clash with the help flags -h and -help
    if (name == "h" || name == "help") {
        throw std::invalid_argument("argument name is reserved for the help flag: " + name);
    }

    // check for default value
    bool default_exists = arg.default_value.has_value();

    // bool arguments must have a bool default, since the flag flips it
    if (arg.type == arg_type::Bool &&
        !(default_exists && std::holds_alternative<bool>(*arg.default_value))) {
        throw std::invalid_argument(name + ": bool arguments need a bool default_value");
    }

    // copies the default if there is one, otherwise leaves value empty
    arg.value = arg.default_value;

    // update the number of args
    num_args = num_args + 1;

    // add names to vector of names
    arg_names.push_back(name);

    // append arg to arg_list
    arg_list.push_back(arg);
}
