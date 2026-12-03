// SPDX-FileCopyrightText: 2026 Simon Gene Gottlieb
// SPDX-License-Identifier: CC0-1.0

// Small tool used by test_bash_completion.sh to test the generated bash completion script
#include <clice/clice.h>

namespace {
auto cliAdd = clice::Argument {
    .args = "add",
    .desc = "adds something",
};
auto cliStrict = clice::Argument {
    .parent = &cliAdd,
    .args   = {"-s", "--strict"},
    .desc   = "strictly adding",
};
auto cliMode = clice::Argument {
    .args    = "--mode",
    .desc    = "mode of operation",
    .value   = int{0},
    .mapping = {{{"fast", 0}, {"slow", 1}}},
};
auto cliInput = clice::Argument {
    .args       = "--input",
    .desc       = "input file",
    .value      = std::string{},
    .completion = [] { return std::vector<std::string>{" -f .txt", "foo", "bar"}; },
};
auto cliName = clice::Argument {
    .args  = "--name",
    .desc  = "a name, without completion",
    .value = std::string{},
};
auto cliCat = clice::Argument {
    .args = "cat",
    .desc = "prints a file",
};
auto cliCatFile = clice::Argument {
    .parent = &cliCat,
    .desc   = "file to print",
    .value  = std::filesystem::path{},
};
auto cliCatAlso = clice::Argument {
    .parent = &cliCat,
    .args   = "--also",
    .desc   = "more files to print",
    .value  = std::vector<std::filesystem::path>{},
};
auto cliEnable = clice::Argument {
    .args = "enable",
    .desc = "switches something on or off",
};
auto cliEnableValue = clice::Argument {
    .parent = &cliEnable,
    .desc   = "on or off",
    .value  = false,
};
auto cliEnableValues = clice::Argument {
    .parent = &cliEnable,
    .args   = "--values",
    .desc   = "more values",
    .value  = std::vector<bool>{},
};
auto cliTags = clice::Argument {
    .args  = "--tags",
    .desc  = "a list of values",
    .value = std::vector<std::string>{},
};
auto cliColor = clice::Argument {
    .args  = "--color",
    .desc  = "a bool value",
    .value = false,
};
}

int main(int argc, char** argv) {
    clice::parse({
        .args            = {argc, argv},
        .desc            = "tool to test the bash completion script",
        .catchExceptions = true,
    });
    return 0;
}
