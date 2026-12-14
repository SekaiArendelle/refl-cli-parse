#pragma once

#include <refl_cli_parse/annotation.hh>

#include <array>
#include <optional>
#include <string>

namespace refl_cli_parse::details {

template<std::size_t N>
struct schema_entry {
    std::string_view name;
    std::array<std::string_view, N> aliases{};
    char short_name{};
    std::optional<bool> required{};
    std::string_view description{};

    constexpr bool matches(std::string_view bare) const {
        if (bare == name) return true;
        for (auto alternate : aliases)
            if (bare == alternate) return true;
        return false;
    }
};

consteval bool overlaps(auto a, auto b) {
    if (a.short_name && a.short_name == b.short_name) return true;
    if (b.matches(a.name)) return true;
    for (auto alternate : a.aliases)
        if (b.matches(alternate)) return true;
    return false;
}

constexpr bool valid_cli_name(std::string_view text) {
    if (text.empty() || text.front() == '-') return false;
    for (unsigned char c : text)
        if (c <= ' ' || c == 127 || c == '=') return false;
    return true;
}

template<std::meta::info M, typename T>
consteval auto single_annotation() {
    static_assert(std::meta::annotations_of_with_type(M, ^^T).size() <= 1,
                  "duplicate CLI annotation");
    auto annotations = std::meta::annotations_of_with_type(M, ^^T);
    if (annotations.empty()) return std::optional<T>{};
    return std::optional<T>{std::meta::extract<T>(annotations.front())};
}

consteval std::string_view default_name(std::meta::info m) {
    std::string text(std::meta::identifier_of(m));
    for (char& c : text)
        if (c == '_') c = '-';
    return std::define_static_string(text);
}

template<std::meta::info M>
consteval auto make_spec() {
    constexpr auto label = single_annotation<M, name>();
    constexpr auto letter = single_annotation<M, short_name>();
    constexpr auto opt = single_annotation<M, optional>();
    constexpr auto req = single_annotation<M, required>();
    constexpr auto help = single_annotation<M, description>();
    static_assert(!opt || !req, "optional and required conflict");
    static_assert(!std::meta::is_type(M) || !(letter || opt || req || help),
                  "command types only support name and alias");
    static_assert(!letter || valid_cli_name({&letter->value, 1}), "invalid short name");

    constexpr auto primary = label ? label->view() : default_name(M);
    static_assert(valid_cli_name(primary), "invalid CLI name");
    constexpr auto result_names = [] {
        constexpr auto count = std::meta::annotations_of_with_type(M, ^^alias).size();
        std::array<std::string_view, count> names{};
        std::size_t i = 0;
        for (auto a : std::meta::annotations_of_with_type(M, ^^alias))
            names[i++] = std::meta::extract<alias>(a).view();
        return names;
    }();
    static_assert([&] {
        for (std::size_t i = 0; i < result_names.size(); ++i) {
            auto text = result_names[i];
            if (!valid_cli_name(text) || text == primary) return false;
            for (std::size_t j = 0; j < i; ++j)
                if (text == result_names[j]) return false;
        }
        return true;
    }(), "invalid or duplicate CLI alias");
    schema_entry<result_names.size()> result{primary, result_names};
    if (letter) result.short_name = letter->value;
    if (opt || req) result.required = req.has_value();
    if (help) result.description = help->view();
    return result;
}

template<std::meta::info M>
inline constexpr auto spec = make_spec<M>();

} // namespace refl_cli_parse::details
