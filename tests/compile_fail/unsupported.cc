#include <refl_cli_parse/refl_cli_parse.hh>
namespace cli = refl_cli_parse;
struct Options { void* data; };
int main(int argc, char** argv) {
    (void)cli::parse<Options>(argc, argv);
}
