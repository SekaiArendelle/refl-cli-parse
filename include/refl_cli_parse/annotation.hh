#pragma once

#include <meta>
#include <string_view>

namespace refl_cli_parse {

namespace details {
// Annotations must be structural. Store the text in static storage so that
// views remain valid after reflection and extraction.
struct annotation_text {
    const char* data;
    std::size_t size;

    consteval explicit annotation_text(std::string_view text)
        : data(std::define_static_string(text)), size(text.size()) {}

    constexpr std::string_view view() const { return {data, size}; }
};
} // namespace details

struct name : details::annotation_text { using annotation_text::annotation_text; };
struct alias : details::annotation_text { using annotation_text::annotation_text; };
struct description : details::annotation_text { using annotation_text::annotation_text; };
struct short_name { char value; };
struct optional {};
struct required {};

} // namespace refl_cli_parse
