#pragma once

#include <memory>
#include <string_view>
#include <type_traits>
#include <utility>

namespace refl_cli_parse {

enum class Kind {
    success,
    unknown_option,
    missing_option,
    missing_value,
    invalid_value,
    duplicate_option,
    missing_command,
    unknown_command,
    unexpected_argument
};

struct UnknownOption { std::string_view option; };
struct MissingOption { std::string_view option; };
struct MissingValue { std::string_view option; };
struct InvalidValue {
    std::string_view option;
    std::string_view value;
};
struct DuplicateOption { std::string_view option; };
struct MissingCommand {};
struct UnknownCommand { std::string_view token; };
struct UnexpectedArgument { std::string_view token; };

template<class T>
struct result {
    const Kind kind;
    union {
        T value;
        UnknownOption unknown_option;
        MissingOption missing_option;
        MissingValue missing_value;
        InvalidValue invalid_value;
        DuplicateOption duplicate_option;
        MissingCommand missing_command;
        UnknownCommand unknown_command;
        UnexpectedArgument unexpected_argument;
    };

    constexpr result(T&& input) noexcept(std::is_nothrow_move_constructible_v<T>)
        : kind(Kind::success), value(std::move(input)) {}

    constexpr result(UnknownOption error) noexcept
        : kind(Kind::unknown_option), unknown_option(error) {}

    constexpr result(MissingOption error) noexcept
        : kind(Kind::missing_option), missing_option(error) {}

    constexpr result(MissingValue error) noexcept
        : kind(Kind::missing_value), missing_value(error) {}

    constexpr result(InvalidValue error) noexcept
        : kind(Kind::invalid_value), invalid_value(error) {}

    constexpr result(DuplicateOption error) noexcept
        : kind(Kind::duplicate_option), duplicate_option(error) {}

    constexpr result(MissingCommand error) noexcept
        : kind(Kind::missing_command), missing_command(error) {}

    constexpr result(UnknownCommand error) noexcept
        : kind(Kind::unknown_command), unknown_command(error) {}

    constexpr result(UnexpectedArgument error) noexcept
        : kind(Kind::unexpected_argument), unexpected_argument(error) {}

    constexpr result(result&& other) noexcept(std::is_nothrow_move_constructible_v<T>)
        : kind(other.kind) {
        switch (kind) {
        case Kind::success:
            std::construct_at(std::addressof(value), std::move(other.value));
            break;
        case Kind::unknown_option:
            std::construct_at(std::addressof(unknown_option), std::move(other.unknown_option));
            break;
        case Kind::missing_option:
            std::construct_at(std::addressof(missing_option), std::move(other.missing_option));
            break;
        case Kind::missing_value:
            std::construct_at(std::addressof(missing_value), std::move(other.missing_value));
            break;
        case Kind::invalid_value:
            std::construct_at(std::addressof(invalid_value), std::move(other.invalid_value));
            break;
        case Kind::duplicate_option:
            std::construct_at(std::addressof(duplicate_option), std::move(other.duplicate_option));
            break;
        case Kind::missing_command:
            std::construct_at(std::addressof(missing_command), std::move(other.missing_command));
            break;
        case Kind::unknown_command:
            std::construct_at(std::addressof(unknown_command), std::move(other.unknown_command));
            break;
        case Kind::unexpected_argument:
            std::construct_at(std::addressof(unexpected_argument), std::move(other.unexpected_argument));
            break;
        }
    }

    constexpr ~result() {
        // All error payloads are trivially destructible.
        if (kind == Kind::success)
            std::destroy_at(std::addressof(value));
    }
};

} // namespace refl_cli_parse
