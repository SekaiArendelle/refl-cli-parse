#pragma once

#include <array>
#include <charconv>
#include <limits>
#include <meta>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace refl_cli_parse::details {

template<class T>
inline constexpr bool is_optional = false;

template<class T>
inline constexpr bool is_optional<std::optional<T>> = true;

template<class T>
inline constexpr bool is_sequence = false;

template<class T, class Alloc>
inline constexpr bool is_sequence<std::vector<T, Alloc>> = true;

template<class T, std::size_t N>
inline constexpr bool is_sequence<std::array<T, N>> = true;

template<class T>
bool convert(std::string_view text, T& out) {
    if constexpr (std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view>) {
        out = text;
    } else if constexpr (std::is_same_v<T, bool>) {
        if (text == "true" || text == "1" || text == "yes" || text == "on")
            out = true;
        else if (text == "false" || text == "0" || text == "no" || text == "off")
            out = false;
        else
            return false;
    } else if constexpr (std::is_arithmetic_v<T>) {
        if (text.empty()) return false;
        // Unary + promotes narrow and wide character types for from_chars.
        decltype(+out) value{};
        const auto end = text.data() + text.size();
        const auto [ptr, ec] = std::from_chars(text.data(), end, value);
        if (ec != std::errc{} || ptr != end) return false;
        if constexpr (!std::is_same_v<decltype(value), T>) {
            if (value < std::numeric_limits<T>::lowest() || value > std::numeric_limits<T>::max())
                return false;
        }
        out = static_cast<T>(value);
    } else if constexpr (std::is_enum_v<T>) {
        template for (constexpr auto e : std::define_static_array(std::meta::enumerators_of(^^T))) {
            if (text == std::meta::identifier_of(e)) {
                out = [:e:];
                return true;
            }
        }
        return false;
    } else if constexpr (is_optional<T>) {
        typename T::value_type value{};
        if (!convert(text, value)) return false;
        out.emplace(std::move(value));
    } else if constexpr (is_sequence<T>) {
        // Build separately so a malformed field leaves the destination intact.
        constexpr bool dynamic = requires { out.get_allocator(); };
        T values = [&] {
            if constexpr (dynamic) return T(out.get_allocator());
            else return T{};
        }();
        std::size_t count = 0;
        while (!text.empty()) {
            const auto comma = text.find(',');
            typename T::value_type value{};
            if (comma == 0 || !convert(text.substr(0, comma), value)) return false;
            if constexpr (dynamic) {
                values.push_back(std::move(value));
            } else {
                if (count == values.size()) return false;
                values[count++] = std::move(value);
            }
            if (comma == text.npos) break;
            text.remove_prefix(comma + 1);
            if (text.empty()) return false;
        }
        if constexpr (!dynamic) {
            if (count != values.size()) return false;
        }
        out = std::move(values);
    } else {
        static_assert(false, "unsupported CLI option type");
    }
    return true;
}

} // namespace refl_cli_parse::details
