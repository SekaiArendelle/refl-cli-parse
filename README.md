# refl-cli-parse

Header-only C++26 command-line parsing from aggregate declarations.

## Build and run

Put a reflection-capable `g++` on PATH. Tested on Windows with MinGW GCC 16.2. Pixi supplies CMake and Ninja. Configuration checks `<meta>`, annotations and splices.

```sh
pixi run test
build-pixi/examples/mycli subcmd1 --arg1=xxx --arg2 yyy --lst=a,b,c
build-pixi/examples/mycli subcmd2 --verbose --jobs 4
```

In a CMake 4.2+ project, use `add_subdirectory(refl-cli-parse)` and link `refl_cli_parse::refl_cli_parse`. The target requests C++26 and `-freflection`. Tests and examples also enable `-fno-exceptions -Werror=switch`.

## Declare the interface

```cpp
#include <refl_cli_parse/refl_cli_parse.hh>
namespace cli = refl_cli_parse;

struct [[=cli::name{"run"}, =cli::alias{"go"}]] Run {
    [[=cli::short_name{'o'}]] std::string_view output_file;
    int jobs = 2;
};
struct Options {
    bool verbose{};
    std::variant<Run> command;
};
```

`tool --verbose go -o file.txt` selects `Run` with two jobs. Call `auto r = cli::parse<Options>(argc, argv)` and switch on `r.kind`. Only read the active union member. `cli::Kind::success` activates `r.value`. Each failure activates the member named after its kind, e.g. `r.invalid_value.option` and `r.invalid_value.value`. See [the exhaustive switch](examples/src/mycli.cc).

- Use default-constructible, movable aggregates without bases. A scope can have zero or one `std::variant` field. If present, a command is required even when the variant has a default member initializer (`command{}`). Put global options before the command. Commands can nest.
- Names preserve case and turn `_` into `-`. Explicit `name` and repeatable `alias` annotations take literal spellings without dashes. `short_name` takes one character.
- An option is required unless its member has a default initializer or its type is `std::optional<T>`. Omitted options keep their initialized values. For example, `bool verbose;` requires an explicit flag or value, while `bool verbose{};` defaults to false.
- Use `--key=value`, `--key value`, `-k=value` or `-k value`. Use `=` for values resembling options. Plain bool flags take `--flag` or `--flag=false`. Repeated options are rejected.
- Use strings, numeric values, enumerator names, or comma-separated `std::vector` and `std::array` elements. Arrays require exactly the declared length. Empty input gives an empty vector.
- Keep argument storage alive while reading `std::string_view` fields or error details. Use `std::string` for owned fields.

Positional arguments, bundled short options and automatic help are not implemented. The `description` annotation currently stores metadata only.
