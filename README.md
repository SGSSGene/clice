<!-- SPDX-FileCopyrightText: 2023 Gottlieb+Freitag <info@gottliebtfreitag.de> -->
<!-- SPDX-License-Identifier: CC0-1.0 -->
# clice
A command-line argument parser for C++20.

When writing a program in C++, command line arguments (CLI) are passed via `argc`/`argv` variables.
These variables must be parsed and converted to provide an easy interface for a program.
Writing a consistent CLI becomes a lot more challenging the more arguments a program takes.

Clice tries to solve this problem and helps the user create help pages, tab-completion and [CWL](https://www.commonwl.org/) tool-description files.

## Features
- Supports all argument types: `--flag`, `-a`, `--a`, `-option`, `/help`, `add`, `+no-opt`
- Supports flags, single-value options, multi-value options, dependent options, commands and subcommands
- Global option registration
- Parsable tree for argument inspection (could be used to generate a help page or in the future a man page).

Clice is the spiritual successor of [sargparse](https://github.com/gottliebtfreitag/sargparse) and [CommonOptions](https://github.com/SGSSGene/CommonOptions).
It shares many of the goals and design principles.

## Core principle
At its core is the `clice::Argument` class, which is meant to be used for creating global objects.
Creating these objects should happen using `designated initializers`, making them very readable.
The interface of these objects is inspired by `std::unique_ptr` or `std::optional`.

A simple example of accepting a `-l` or `--log_level` option:

```c++
auto cliLogLevel = clice::Argument {
    .args = {"-l", "--log_level"},
    .desc = "Logging level. 0: none, 1: errors, 2: all",
    .value = size_t{1},
};
```

The object `cliLogLevel` can now be used via `if (cliLogLevel)` to check if this option was set.
To access the value that was set, use `size_t logLevel = *cliLogLevel`.
Unlike `std::unique_ptr` and `std::optional`, dereferencing is always possible.
It will return the value given to `.value` on initialization.

For more details on `clice::Argument` options, see the reference further down.


## The clice::Argument object
```c++
auto my_complete() -> std::vector<std::string>;
void onAvailable();

auto cliOpt = clice::Argument {
    .parent      = &otherOption,          // A pointer to a parent object; if given, this option is only evaluated if the parent option was set before
    .args        = {"-o", "--option"},    // A list of arguments by which this option can be triggered on the command line
    .env         = {"MY_ENV"},            // A list of environment variables that are used (if values are given via environment and CLI, the CLI argument overrides the env)
    .id          = "file_nbr",            // For help page (and similar), a name for the value given
    .desc        = "something required", // Description, used for help page (and similar)

    .value       = size_t{0},             // Value type and default value
    .suffix      = "s",                   // Default: std::nullopt, enforces some suffix to be attached to this value
    .completion  = my_complete,           // A function that returns possible values for completion
    .cb          = onAvailable,           // This function is triggered at the end of the parsing step, if the value of this option was given
    .cb_priority = 100,                   // Orders callbacks of multiple arguments; lower values run first (default 100)
    .mapping     = std::nullopt,          // A mapping from strings to values, no mapping used if not given (or std::nullopt)
                                          // e.g. (for a string to int mapping)
                                          // {{
                                          //     {"mode1", 0},
                                          //     {"mode2", 1}
                                          // }};
    .tags        = {"sometag"},            // List of tags, known tags: "required" (value must be given), "ignore-required" (callback is run even if not all required values are present), "short: <name>" (shown instead of the value type in help)
};

auto my_complete() -> std::vector<std::string> {
    return {"file1", "file2"};
}

void onAvailable() {
    std::cout << "The option -o, --option was set on the command line\n";
}
```

## Reference
#### `.parent` - dependent option
Takes a pointer to a different `clice::Argument`, making this option only valid if the parent command was set on the command line previously.

In the next example the `-s` or `--strict` flag can only be set if `add` was previously set.
This allows something like `./my_program add -s` but does not allow `./my_program -s`.
```c++
auto cliAdd = clice::Argument {
    .args = {"add"},
    .desc = "example: adds something to something",
};
auto cliStrict = clice::Argument {
    .parent = &cliAdd,
    .args   = {"-s", "--strict"},
    .desc   = "strictly adding (whatever this means)",
};
```

#### `.args` - argument triggers
A list of arguments that can be set. The recommendation is to use something like: `--longOption`, `-s` or `add`.

#### `.env` - alternative environment variables
Since reading environment variables is so common, this is also included in clice.
This takes a list of environment variables. If an option is not set on the command line, the environment variable is read
and its value is used.

#### `.id` - help page helper
This is a simple helper descriptor for the help page. The help page prints something like this for your options:
```
    -t, --threads UINT64 - set the number of threads used to load a file
```
If `.id` is set, `UINT64` is replaced by it, e.g. `.id = "NbrOfThreads"`:
```
    -t, --threads NbrOfThreads - set the number of threads used to load a file
```
#### `.desc` - argument description
The description of the argument. Shown in the help page and the CWL tool-description file.

#### `.value` - Type and default value of this argument
Many argument parsers distinguish between several types of arguments. The most common ones are "flag", "option" and "command".

- A flag is an argument that takes no value `--verbose`
- An option is an argument that takes one (or sometimes more) values `--threads 5`
- A command is an argument that has no leading dashes `add`

In clice, these are all `clice::Argument`.
To create a flag or a command, use an argument without a value:
```c++
auto cliAdd    = clice::Argument{ .args = {"add"}};
auto cliStrict = clice::Argument{ .args = {"--strict"}};
```

For arguments that take extra parameters, `.value` determines what type of values it accepts and what its default value
is if none is provided.

```c++
auto cliThreads = clice::Argument {
    .args = {"--threads"},
    .value = size_t{1},
};
auto cliWord = clice::Argument {
    .args = {"--word"},
    .value = std::string{},
};
```

Arguments without `.value` only provide an implicit conversion to a bool, allowing them to be used
in `if` statements like `if (cliAdd) {...}`
Arguments with `.value` additionally provide dereference operators (`*`, `->`) to access the values like
`size_t x = *cliThreads` or `size_t x = cliWord->size()`.

Note that dereferencing is always possible, even if the argument was not given on the command line. It falls back to the default value, which is the one specified when constructing the argument.

#### `.suffix` - argument suffix
This enforces that the argument must be written with a suffix type.
This forces the user to write `--timeout 5s` making clear that the time is in seconds.
In combination with the scaling suffixes, this enables writing stuff like `--timeout 10ms`.

```c++
auto cliTimeout = clice::Argument {
    .args   = {"--timeout"},
    .desc   = "a timeout in seconds",
    .value  = double{0.01},
    .suffix = "s",
};
```

#### `.completion` - callback to a completion function
Returns the values offered when tab-completing this option's value, one string per candidate.
The first returned line can be a hint that changes how the shell completes:

- `" -f "` completes file names
- `" -d "` completes directory names
- `" -f .ext"` completes files with the extension `.ext`

The other returned lines are offered as well, next to the files or directories.

Without `.completion`, some values are completed automatically, for options and positional arguments alike:

- `std::filesystem::path` (or a list of them) completes file names
- `bool` (or a list of them) completes `false` and `true`
- arguments with a `.mapping` complete its keys

#### `.cb` - callback on argument present
This function is called at the end of the parsing step.
This allows arguments to verify the correctness of the given values or to trigger more complex behavior before the program is executed.

#### `.cb_priority` - callback priority
If multiple `.cb` options are available, one might want some to run before others.
The `.cb_priority` is a size_t defaulted to 100. The lower the value, the earlier it is executed.

#### `.mapping` - mapping arguments to values
Under some circumstances, for example when using enums, a user wants to map string values into the value domain.
```c++
auto cliLogLevel = clice::Argument {
    .args    = {"-l", "--log_level"},
    .desc    = "log level, valid values: \"none\", \"error\", \"warning\" and \"verbose\"",
    .value   = size_t{0},
    .mapping = {{
        {"none", 0},
        {"error", 1},
        {"warning", 2},
        {"verbose", 3}
    }}
};
```

#### `.tags` - giving arguments magic properties
Currently three tags are supported:

- "required": enforces that the argument was given on the command line or through one of its `.env` variables
- "ignore-required": allows an argument's `.cb` function to be executed even if some "required" argument is missing (this is needed to implement something like '--help'). Such callbacks only run if no callback with a lower `cb_priority` that lacks this tag is triggered; otherwise parsing fails with an error naming the blocking option.
- "short: <name>": shows `<name>` instead of the value type in the help page, e.g. `"short: FILE"` shows `--in FILE`


## Examples


```c++
#include <clice/clice.h>
#include <iostream>

auto cliAdd = clice::Argument {
    .args   = {"add"},
    .desc   = "adds some stuff",
};
auto cliVerbose = clice::Argument {
    .parent = &cliAdd,
    .args   = {"--verbose", "-v"},
    .desc   = "detailed description of what is happening",
};

auto cliRequired = clice::Argument {
    .args   = {"-r", "--required"},
    .desc   = "something required",
    .value  = size_t{0},
    .tags   = {"required"},
};

int main(int argc, char** argv) {
    try {
        clice::parse(argc, argv);
    } catch (...) {
        std::cerr << "parsing failed" << "\n";
        return 1;
    }

    std::cout << cliAdd << "\n";
    std::cout << "  " << cliVerbose << "\n";
    std::cout << "required: " << *cliRequired << "\n";
    return 0;
}
```

Or an extremely reduced main, including parsing, help generation and exception catching:
```c++
#include <clice/clice.h>

namespace {
auto cliVerbose = clice::Argument{
    .args   = {"-v", "--verbose"},
    .desc   = "detailed description of what is happening",
};
auto cliNbr     = clice::Argument{
    .args   = {"-n", "--nbr"},
    .id     = "<nbr>",
    .desc   = "setting some nbr",
    .value  = 5,
};
}
int main(int argc, char** argv) {
    clice::parse({
        .args = {argc, argv},
        .desc = "Tool that does amazing things",
        .allowDashCombi  = true, // default false, -a -b -> -ab
        .helpOpt         = true, // default false, registers a --help option and generates the help page
        .catchExceptions = true, // default false, catches exceptions and prints them to the command line and exits with code 1
        .run = [&]() {
            std::cout << "verbose: " << cliVerbose << "\n";
            std::cout << "nbr: " << *cliNbr << "\n";
        }
    });
    return 0;
}
```

## Bash/Zsh completion
Just run `eval "$(CLICE_GENERATE_COMPLETION=$$ ./clice-demo)"` and enjoy
tab-completion when running `./clice-demo`.

With `$$`, clice detects the shell through `/proc`, which only exists on Linux.
On other systems, name the shell instead, e.g. `eval "$(CLICE_GENERATE_COMPLETION=zsh ./clice-demo)"` (or `bash`).

## Other projects

There are many other C++ CLI parsers out there. Maybe you should also write your own?

Only [wahl](https://github.com/dominiklohmann/wahl) has a global registration mechanism similar to clice's.

- [argagg](https://github.com/vietjtnguyen/argagg)
- [Argengine](https://github.com/juzzlin/Argengine)
- [argh!](https://github.com/adishavit/argh)
- [argparse](https://github.com/p-ranav/argparse)
- [argparse-cpp](https://github.com/magiruuvelvet/argparse-cpp)
- [args (by pfultz2)](https://github.com/pfultz2/args)
- [args (by taywee)](https://github.com/taywee/args)
- [args-parser](https://github.com/igormironchik/args-parser)
- [az-cli](https://github.com/sergeniously/az-cli) (💤>3 years)
- [ccli](https://github.com/fknfilewalker/ccli)
- [clippson](https://github.com/heavywatal/clippson)
- [clips](https://github.com/9km-cn/clips) (💤>5 years)
- [CLI11](https://github.com/CLIUtils/CLI11)
- [CLI](https://www.codesynthesis.com/projects/cli/)
- [cli.cpp](https://github.com/KoltesDigital/cli.cpp) (💤>9 years)
- [clipp](https://github.com/muellan/clipp) (💤>6 years)
- [clicky](https://github.com/auth-xyz/clicky)
- [cmdlime](https://github.com/kamchatka-volcano/cmdlime) (configure outside)
- [cmdr-cxx](https://github.com/hedzr/cmdr-cxx)
- [cpp_cli](https://github.com/TheLandfill/cpp_cli)
- [cpp-commander](https://github.com/yitsushi/cpp-commander)
- [cxxopts](https://github.com/jarro2783/cxxopts)
- [dimcli](https://github.com/gknowles/dimcli)
- [docopt.cpp](https://github.com/docopt/docopt.cpp) (💤>3 years)
- [gethin](https://github.com/MattiasLiljeson/gethin) (💤>6 years)
- [gflags](https://gflags.github.io/gflags/)
- [Lyra](https://github.com/bfgroup/Lyra)
- [option-parser](https://github.com/lukedeo/option-parser) (💤>6 years)
- [opzioni](https://github.com/ggabriel96/opzioni)
- [popl](https://github.com/badaix/popl) (💤>4 years)
- [Program Options (boost)](https://github.com/boostorg/program_options)
- [QCommandLineParser](https://doc.qt.io/archives/qt-5.15/qcommandlineparser.html)
- [RaptorCLI](https://github.com/smegg99/RaptorCLI)
- [Sharg](https://github.com/seqan/sharg-parser)
- [TCLAP](https://tclap.sourceforge.net/)
- [The Lean Mean C++ Option Parser](https://sourceforge.net/projects/optionparser/) (💤>8 years)
- [wahl](https://github.com/dominiklohmann/wahl) (💤>4 years)

💤: projects without updates for more than a year (as of 30 June 2025)
