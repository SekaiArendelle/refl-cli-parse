#include <refl_cli_parse/refl_cli_parse.hh>
namespace cli = refl_cli_parse;
struct Options { int count; [[=cli::alias{"count"}]] int size; };
int main(int argc, char** argv) {
    (void)cli::parse<Options>(argc, argv);
}
