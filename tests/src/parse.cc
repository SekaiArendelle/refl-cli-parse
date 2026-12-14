#include <refl_cli_parse/refl_cli_parse.hh>
#include <cassert>

namespace cli = refl_cli_parse;
using cli::Kind;

struct [[=cli::alias{"go"}]] Run {
    [[=cli::short_name{'o'}, =cli::alias{"out"}]] std::string_view output_file;
    int jobs = 2;
    std::optional<std::vector<int>> ids;
};
struct Remote { std::variant<Run> action; };
struct Options {
    [[=cli::short_name{'v'}]] bool verbose{};
    std::variant<Run, Remote> command{};
};
struct Required {
    int count;
    bool force;
};
struct Defaults {
    std::string str1;
    std::string str2{};
    std::optional<int> limit;
    std::optional<int> retries{3};
    std::vector<int> sizes{1, 2};
    bool color{true};
};

template<class T = Options, class... Args>
auto run(Args... args) {
    const char* argv[]{"test", args...};
    return cli::parse<T>(std::size(argv), argv);
}

int main() {
    auto nested = run("-v", "Remote", "go", "--out=test", "--ids", "1,2");
    assert(nested.kind == Kind::success && nested.value.verbose);
    auto& command = std::get<Run>(std::get<Remote>(nested.value.command).action);
    assert(command.jobs == 2 && command.output_file == "test" && command.ids->at(1) == 2);
    assert(run("Run", "-o", "file", "--jobs", "-3").kind == Kind::success);
    assert(run().kind == Kind::missing_command);
    assert(run("Remote").kind == Kind::missing_command);
    assert(run("run").kind == Kind::unknown_command);
    assert(run("--Verbose").kind == Kind::unknown_option);
    assert(run("Run").kind == Kind::missing_option);
    assert(run("Run", "--output-file").kind == Kind::missing_value);
    assert(run("Run", "--out", "-o").kind == Kind::missing_value);
    assert(run("Run", "--jobs=x").kind == Kind::invalid_value);
    assert(run("Run", "--out=x", "-o=y").kind == Kind::duplicate_option);
    assert(run("Run", "--output-file=x", "extra").kind == Kind::unexpected_argument);
    auto missing = run<Defaults>();
    assert(missing.kind == Kind::missing_option && missing.missing_option.option == "str1");
    auto defaults = run<Defaults>("--str1=x");
    assert(defaults.kind == Kind::success && defaults.value.str2.empty());
    assert(!defaults.value.limit && defaults.value.retries == 3 && defaults.value.color);
    assert(defaults.value.sizes == std::vector<int>({1, 2}));
    auto supplied = run<Defaults>("--str1=x", "--color=false", "--sizes=5", "--retries=0");
    assert(supplied.kind == Kind::success && !supplied.value.color);
    assert(supplied.value.sizes == std::vector<int>{5} && supplied.value.retries == 0);
    assert(run<Required>("--force").kind == Kind::missing_option);
    assert(run<Required>("--count=0").kind == Kind::missing_option);
    assert(run<Required>("--count=0", "--force=false").kind == Kind::success);
}
