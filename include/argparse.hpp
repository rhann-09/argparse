// Command line argument parser, a simple C++ version of Python's argparse.
//
// Declarations only: the function bodies are in src/argparse.cpp.
#pragma once  // only include this header once per .cpp file, even if #included twice

#include <map>
#include <optional>
#include <stdexcept>  // std::invalid_argument, thrown by parse_args and add_argument
#include <string>
#include <variant>
#include <vector>


// define new type arg_type where String, Int, Float, Bool (actually integers) are allowed values.
enum class arg_type {String, Int, Float, Bool};

// creating alias `arg_value`. `std::variant` creates a union
using arg_value = std::variant<std::string, long long, double, bool>;

/// @brief define an input argument for `parser` class
struct argument {
    /// @brief name of input argument
    std::string name;
    /// @brief help string for input argument
    std::string help;
    /// @brief expected input type for type check e.g. `arg_type::Bool`
    arg_type type;
    /// @brief set the default value, required for arg_type::Bool
    /// `{}` starts it empty, so it can be left out of `add_argument({...})`
    /// without a -Wextra "missing initializer" warning
    std::optional<arg_value> default_value{};
    /// @brief filled in by parser class, any input value is overwritten
    std::optional<arg_value> value{};
};

/// @brief Input Parser class
class parser {

private:
    /// @brief vector of arguments added
    std::vector<argument> arg_list;

    /// @brief vector of arg names
    std::vector<std::string> arg_names;

    /// @brief number of arguments
    int num_args = 0;

    /// @brief convert `char* argv[]` to vector of strings.
    /// @param argc `int argc` number of input arguments.
    /// @param argv `char* argv[]` arguments character array.
    /// @return vector of strings excluding the program name.
    std::vector<std::string> in_args_to_str_vec(int argc, char* argv[]);

    /// @brief check if `name` contains only valid characters
    /// @param name input string
    /// @return boolean, true if valid, false if invalid
    bool is_valid_name(const std::string& name);

    /// @brief convert an argument name to its command line flag, e.g. `arg_name` -> `-arg-name`
    /// @param name argument name
    /// @return command line flag
    std::string to_flag(const std::string& name);

    /// @brief convert the text after `=` to the argument's type (the type check)
    /// @param arg the argument the text belongs to
    /// @param text the text after the `=`, e.g. "5" from "-arg2=5"
    /// @return the converted value, throws `std::invalid_argument` if the text doesn't match the type
    arg_value convert_value(const argument& arg, const std::string& text);

    /// @brief placeholder shown after `=` in the help, e.g. `arg_type::Int` -> "<int>"
    /// @param type the argument's type
    /// @return placeholder text, empty for `arg_type::Bool` (bool flags take no value)
    std::string type_hint(arg_type type);

    /// @brief convert a value to text for the help, e.g. 1e-3 -> "0.001"
    /// @param value the value to convert
    /// @return the value as text
    std::string value_to_string(const arg_value& value);

    /// @brief build the help text listing every argument
    /// @param prog program path, `argv[0]`
    /// @return the help text
    std::string help_text(const std::string& prog);

public:
    /// @brief parse the command line into the added arguments.
    /// `-h` or `-help` as the only flag prints the help and exits the program
    /// (status 0), like Python's argparse.
    /// @param argc `int argc` from main
    /// @param argv `char* argv[]` from main
    /// @return map of argument name -> value, throws `std::invalid_argument` on bad input
    std::map<std::string, arg_value> parse_args(int argc, char* argv[]);

    /// @brief add argument to parser and check arg.
    /// The names `h` and `help` are reserved for the help flag.
    /// @param arg input `argument`
    void add_argument(argument arg);
};
