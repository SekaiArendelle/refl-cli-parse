#include <refl_cli_parse/refl_cli_parse.hh>
namespace cli = refl_cli_parse;
struct Run {};
struct [[=cli::name{"Run"}]] Other {};
struct Options { std::variant<Run, Other> command; };
int main(int argc, char** argv) {
    (void)cli::parse<Options>(argc, argv);
}
