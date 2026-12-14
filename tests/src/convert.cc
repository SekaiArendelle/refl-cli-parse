#include <refl_cli_parse/details/convert.hh>

#include <cassert>

using namespace refl_cli_parse::details;

enum class mode { slow = -1, fast = 7 };

static_assert(is_optional<std::optional<int>> && !is_optional<int>);
static_assert(is_sequence<std::vector<bool>> && is_sequence<std::array<int, 2>>);
static_assert(!is_sequence<std::string> && !is_sequence<std::optional<int>>);

int main() {
    std::string s;
    std::string_view view;
    constexpr std::string_view input = "a,b";
    assert(convert(input, s) && s == input);
    assert(convert(input, view) && view == input && view.data() == input.data());
    assert(convert("", s) && s.empty());

    int i{};
    assert(convert("-42", i) && i == -42);
    for (auto invalid : {"", "12x", " 2", "999999999999999999999"})
        assert(!convert(invalid, i) && i == -42);
    unsigned u{};
    assert(convert("12", u) && u == 12 && !convert("-1", u));
    char16_t code{};
    assert(convert("65", code) && code == u'A');
    assert(!convert("65536", code) && code == u'A');
    float f{};
    assert(convert("1.25", f) && f == 1.25f);
    assert(!convert("1.2x", f) && f == 1.25f);
    double d{};
    assert(convert("-2e3", d) && d == -2000);

    bool b{};
    for (auto yes : {"true", "1", "on", "yes"}) assert(convert(yes, b) && b);
    for (auto no : {"false", "0", "off", "no"}) assert(convert(no, b) && !b);
    assert(!convert("2", b));

    mode m = mode::slow;
    assert(convert("fast", m) && m == mode::fast);
    assert(!convert("Fast", m) && !convert("7", m) && m == mode::fast);
    std::optional<int> n;
    assert(!convert("bad", n) && !n);
    assert(convert("4", n) && n == 4);
    assert(!convert("", n) && n == 4);

    std::vector<int> v{9};
    assert(convert("1,-2,3", v) && v == std::vector<int>({1, -2, 3}));
    for (auto invalid : {",1", "2,", "2,,3", "4,x"})
        assert(!convert(invalid, v) && v == std::vector<int>({1, -2, 3}));
    assert(convert("", v) && v.empty());
    std::vector<bool> flags;
    assert(convert("true,0", flags) && flags == std::vector<bool>({true, false}));
    std::array<mode, 2> pair{};
    assert(convert("slow,fast", pair));
    assert(!convert("fast", pair) && !convert("fast,slow,fast", pair));
    assert(pair[0] == mode::slow && pair[1] == mode::fast);
    std::optional<std::vector<std::string_view>> words;
    assert(convert(input, words) && words->size() == 2 && words->back() == "b");
}
