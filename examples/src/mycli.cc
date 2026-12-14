#include <refl_cli_parse/refl_cli_parse.hh>

#include <iostream>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

namespace cli = refl_cli_parse;

struct [[=cli::name{"subcmd1"}]] SubCmd1 {
    std::string_view arg1;
    std::string_view arg2;
    [[=cli::name{"lst"}]] std::vector<std::string_view> arg3;
};

struct [[=cli::name{"subcmd2"}]] SubCmd2 {
    std::optional<int> jobs;
    [[=cli::optional{}]] bool verbose = false;
};

struct CliArg {
    std::variant<SubCmd1, SubCmd2> command;
};

void print_command(const SubCmd1& cmd) {
    std::cout << "subcmd1\narg1=" << cmd.arg1 << "\narg2=" << cmd.arg2 << "\nlst=";
    std::string_view separator;
    for (auto item : cmd.arg3) {
        std::cout << separator << item;
        separator = ",";
    }
    std::cout << '\n';
}

void print_command(const SubCmd2& cmd) {
    std::cout << "subcmd2\njobs=";
    if (cmd.jobs)
        std::cout << *cmd.jobs;
    else
        std::cout << "(unset)";
    std::cout << "\nverbose=" << std::boolalpha << cmd.verbose << '\n';
}

int main(int argc, char** argv) {
    const auto result = cli::parse<CliArg>(argc, argv);
    switch (result.kind) {
    case cli::Kind::success:
        std::visit([](const auto& cmd) { print_command(cmd); }, result.value.command);
        return 0;
    case cli::Kind::unknown_option:
        std::cerr << "Unknown option: " << result.unknown_option.option << '\n';
        break;
    case cli::Kind::missing_option:
        std::cerr << "Missing option: " << result.missing_option.option << '\n';
        break;
    case cli::Kind::missing_value:
        std::cerr << "Missing value for " << result.missing_value.option << '\n';
        break;
    case cli::Kind::invalid_value:
        std::cerr << "Invalid value for " << result.invalid_value.option
                  << ": " << result.invalid_value.value << '\n';
        break;
    case cli::Kind::duplicate_option:
        std::cerr << "Duplicate option: " << result.duplicate_option.option << '\n';
        break;
    case cli::Kind::missing_command:
        std::cerr << "Missing command: expected subcmd1 or subcmd2\n";
        break;
    case cli::Kind::unknown_command:
        std::cerr << "Unknown command: " << result.unknown_command.token << '\n';
        break;
    case cli::Kind::unexpected_argument:
        std::cerr << "Unexpected argument: " << result.unexpected_argument.token << '\n';
        break;
    }
    return 1;
}
