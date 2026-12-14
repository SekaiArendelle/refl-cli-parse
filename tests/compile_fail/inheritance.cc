#include <refl_cli_parse/refl_cli_parse.hh>

struct Common { int count; };
struct Options : Common { bool verbose; };

int main(int argc, char** argv) {
    (void)refl_cli_parse::parse<Options>(argc, argv);
}
