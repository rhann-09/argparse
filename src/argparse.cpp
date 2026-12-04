// Function bodies for the parser class declared in include/argparse.hpp.
//
// Each function is written as `parser::function_name`, which tells the compiler
// it belongs to the parser class (and can use its private members).
#include "argparse.hpp"

#include <algorithm>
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

std::map<std::string, arg_value> parser::parse_args(int argc, char* argv[]) {

    if (num_args == 0) {
        throw std::invalid_argument("No arguments specified ");
    }

    char separator = '=';  // "" is a string '' is a char

    // convert char array to vector of strings
    std::vector<std::string> args = in_args_to_str_vec(argc, argv);

    // the shell splits the command line on spaces, so each token is one argument,
    // e.g. "-arg1=hello" or "-arg4". tokens can be in any order because each
    // one is matched to its argument by flag below.
    for (const std::string& token : args) {

        // split at the first '=': "-arg2=5" -> flag "-arg2".
        // a bool flag like "-arg4" has no '=', so pos is npos and
        // substr(0, npos) gives the whole token.
        auto pos = token.find(separator);  // not int, is size_t
        std::string flag = token.substr(0, pos);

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
