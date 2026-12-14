#include <refl_cli_parse/result.hh>

#include <cassert>
#include <type_traits>
#include <utility>

namespace {
using namespace refl_cli_parse;

struct Tracked {
    static inline int live = 0;
    static inline int destroyed = 0;
    int payload;

    explicit Tracked(int n) : payload(n) { ++live; }
    Tracked(Tracked&& other) noexcept : payload(std::exchange(other.payload, -1)) { ++live; }
    ~Tracked() {
        --live;
        ++destroyed;
    }
};

using Result = result<Tracked>;
static_assert(std::is_same_v<decltype(Result::kind), const Kind>);
static_assert(!std::is_copy_constructible_v<Result>);
static_assert(std::is_nothrow_move_constructible_v<Result>);

void test_success() {
    Result source = Tracked{42};
    assert(source.kind == Kind::success && source.value.payload == 42);
    assert(Tracked::live == 1 && Tracked::destroyed == 1);
    {
        Result moved = std::move(source);
        assert(moved.kind == Kind::success && moved.value.payload == 42);
        assert(source.kind == Kind::success && source.value.payload == -1);
        assert(Tracked::live == 2 && Tracked::destroyed == 1);
    }
    assert(Tracked::live == 1 && Tracked::destroyed == 2);
}

void check_error(Result source, Kind expected, auto check_payload) {
    assert(source.kind == expected);
    check_payload(source);
    Result moved = std::move(source);
    assert(moved.kind == expected);
    check_payload(moved);
}

void test_errors() {
    check_error(UnknownOption{"--bad"}, Kind::unknown_option, [](const Result& r) {
        assert(r.unknown_option.option == "--bad");
    });
    check_error(MissingOption{"--file"}, Kind::missing_option, [](const Result& r) {
        assert(r.missing_option.option == "--file");
    });
    check_error(MissingValue{"--out"}, Kind::missing_value, [](const Result& r) {
        assert(r.missing_value.option == "--out");
    });
    check_error(InvalidValue{"--count", "abc"}, Kind::invalid_value, [](const Result& r) {
        assert(r.invalid_value.option == "--count");
        assert(r.invalid_value.value == "abc");
    });
    check_error(DuplicateOption{"-v"}, Kind::duplicate_option, [](const Result& r) {
        assert(r.duplicate_option.option == "-v");
    });
    check_error(MissingCommand{}, Kind::missing_command, [](const Result& r) {
        static_assert(std::is_same_v<decltype(r.missing_command), MissingCommand>);
    });
    check_error(UnknownCommand{"push"}, Kind::unknown_command, [](const Result& r) {
        assert(r.unknown_command.token == "push");
    });
    check_error(UnexpectedArgument{"extra"}, Kind::unexpected_argument, [](const Result& r) {
        assert(r.unexpected_argument.token == "extra");
    });
}
} // namespace

int main() {
    test_errors();
    assert(Tracked::live == 0 && Tracked::destroyed == 0);
    test_success();
    assert(Tracked::live == 0 && Tracked::destroyed == 3);
}
