#include <refl_cli_parse/details/schema.hh>

namespace {
using namespace refl_cli_parse;
using details::spec;
using details::overlaps;

struct [[=name{"build"}, =alias{"make"}, =alias{"compile"}]] Build_Command {
    int CPU_count;
    [[=name{"output_file"}, =alias{"out"}, =alias{"dest"}, =short_name{'o'},
      =required{}, =description{"Write output here"}]] int output;
    [[=optional{}, =short_name{'v'}]] bool verbose;
};

struct Other_Command {
    [[=alias{"dest"}]] int path;
    [[=short_name{'o'}]] int other;
    int out;
};

constexpr auto command = spec<^^Build_Command>;
static_assert(command.name == "build" && command.matches("make") && command.matches("compile"));
static_assert(spec<^^Other_Command>.name == "Other-Command");
constexpr auto cpu = spec<^^Build_Command::CPU_count>;
static_assert(cpu.name == "CPU-count" && !cpu.matches("cpu-count"));
static_assert(!cpu.required.has_value() && !cpu.short_name && cpu.description.empty());
constexpr auto output = spec<^^Build_Command::output>;
static_assert(output.matches("output_file") && output.matches("out") && output.matches("dest"));
static_assert(!output.matches("output") && !output.matches("--out") && !output.matches("o"));
static_assert(output.short_name == 'o' && output.required == true);
static_assert(output.description == "Write output here");
static_assert(spec<^^Build_Command::verbose>.required == false);
static_assert(overlaps(output, spec<^^Other_Command::path>));
static_assert(overlaps(output, spec<^^Other_Command::other>));
static_assert(overlaps(spec<^^Other_Command::out>, output));
static_assert(!overlaps(cpu, command));
static_assert(!overlaps(output, spec<^^Build_Command::verbose>));

constexpr auto output_member = ^^Build_Command::output;
} // namespace

int main() {
    typename [:^^Build_Command:] args{};
    args.[:output_member:] = 42;
    return args.output == 42 && spec<output_member>.matches("dest") ? 0 : 1;
}
