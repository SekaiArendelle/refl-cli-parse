#pragma once

#include "details/convert.hh"
#include "details/schema.hh"
#include "result.hh"

#include <bitset>
#include <span>
#include <variant>

namespace refl_cli_parse {
namespace details {

template<class T>
inline constexpr bool commands = false;

template<class... Ts>
inline constexpr bool commands<std::variant<Ts...>> = true;

template<class T>
inline constexpr auto members = std::define_static_array(
    std::meta::nonstatic_data_members_of(^^T, std::meta::access_context::unchecked()));

template<std::meta::info M>
using field_type = [:std::meta::type_of(M):];

template<class T>
consteval bool unique_options() {
    unsigned variants = 0;
    template for (constexpr auto m : members<T>) {
        if constexpr (commands<field_type<m>>) {
            ++variants;
        } else {
            template for (constexpr auto n : members<T>) {
                if constexpr (m != n && !commands<field_type<n>>)
                    if (overlaps(spec<m>, spec<n>)) return false;
            }
        }
    }
    return variants <= 1;
}

template<class V>
inline constexpr auto alternatives = std::define_static_array(std::meta::template_arguments_of(^^V));

template<class V>
consteval bool unique_commands() {
    std::size_t index = 0;
    template for (constexpr auto a : alternatives<V>) {
        std::size_t other = 0;
        template for (constexpr auto b : alternatives<V>) {
            if (other++ < index && overlaps(spec<a>, spec<b>)) return false;
        }
        ++index;
    }
    return true;
}

template<class T>
bool starts_option(std::string_view token) {
    if (token.starts_with("--")) return true;
    if (!token.starts_with('-') || token.size() < 2 ||
        (token.size() > 2 && token[2] != '=')) return false;
    template for (constexpr auto m : members<T>) {
        if constexpr (!commands<field_type<m>>)
            if (spec<m>.short_name == token[1]) return true;
    }
    return false;
}

using arguments = std::span<const char* const>;

template<class Root, class T>
result<Root> parse_scope(Root& root, T& object, arguments args) {
    static_assert(std::is_aggregate_v<T> && !std::is_union_v<T>, "expected a CLI aggregate");
    static_assert(std::meta::bases_of(^^T, std::meta::access_context::unchecked()).empty(),
                  "CLI aggregates cannot have base classes");
    static_assert(unique_options<T>(), "conflicting CLI options or multiple command variants");
    std::bitset<members<T>.size()> seen;
    while (!args.empty()) {
        std::string_view token = args.front();
        if (!token.starts_with('-')) break;
        args = args.subspan(1);
        const bool long_form = token.starts_with("--");
        auto key = token.substr(long_form ? 2 : 1);
        const auto eq = key.find('=');
        const auto bare = key.substr(0, eq);
        bool matched = false;
        std::size_t index = 0;
        template for (constexpr auto m : members<T>) {
            using F = field_type<m>;
            if constexpr (!commands<F>) {
                constexpr auto option = spec<m>;
                if (long_form ? option.matches(bare) :
                    (bare.size() == 1 && option.short_name && bare.front() == option.short_name)) {
                    if (seen[index]) return DuplicateOption{option.name};
                    seen.set(index);
                    matched = true;
                    std::string_view text;
                    if (eq != key.npos) {
                        text = key.substr(eq + 1);
                    } else if constexpr (std::is_same_v<F, bool>) {
                        text = "true";
                    } else {
                        if (args.empty() || starts_option<T>(args.front()))
                            return MissingValue{option.name};
                        text = args.front();
                        args = args.subspan(1);
                    }
                    if (!convert(text, object.[:m:])) return InvalidValue{option.name, text};
                }
            }
            ++index;
        }
        if (!matched) return UnknownOption{token};
    }

    std::size_t index = 0;
    template for (constexpr auto m : members<T>) {
        using F = field_type<m>;
        if constexpr (!commands<F>) {
            constexpr bool needed = spec<m>.required.value_or(!is_optional<F> && !std::is_same_v<F, bool>);
            if (needed && !seen[index]) return MissingOption{spec<m>.name};
        }
        ++index;
    }
    template for (constexpr auto m : members<T>) {
        using F = field_type<m>;
        if constexpr (commands<F>) {
            static_assert(unique_commands<F>(), "conflicting subcommands");
            if (args.empty()) return MissingCommand{};
            template for (constexpr auto a : alternatives<F>) {
                if (spec<a>.matches(args.front())) {
                    using Command = [:a:];
                    auto& next = object.[:m:].template emplace<Command>();
                    return parse_scope(root, next, args.subspan(1));
                }
            }
            return UnknownCommand{args.front()};
        }
    }
    if (!args.empty()) return UnexpectedArgument{args.front()};
    return std::move(root);
}

} // namespace details

template<class T>
[[nodiscard]] result<T> parse(int argc, const char* const* argv) {
    T object{};
    details::arguments args(argv, static_cast<std::size_t>(argc));
    return details::parse_scope(object, object, args.empty() ? args : args.subspan(1));
}

} // namespace refl_cli_parse
