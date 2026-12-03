// SPDX-FileCopyrightText: 2025 Simon Gene Gottlieb
// SPDX-License-Identifier: CC0-1.0
#include "someheader.h"

#include <clice/clice.h>
#include <catch2/catch_all.hpp>

#include <cstdlib>
#include <string>

template <typename T>
concept dereferenceable = requires(T t) {
    { *t };
};

// sets an environment variable for the lifetime of this object
struct ScopedEnv {
    std::string name;
    ScopedEnv(std::string _name, std::string const& value)
        : name{std::move(_name)}
    {
#ifdef _WIN32
        _putenv_s(name.c_str(), value.c_str());
#else
        setenv(name.c_str(), value.c_str(), 1);
#endif
    }
    ~ScopedEnv() {
#ifdef _WIN32
        _putenv_s(name.c_str(), "");
#else
        unsetenv(name.c_str());
#endif
    }
    ScopedEnv(ScopedEnv const&) = delete;
    auto operator=(ScopedEnv const&) -> ScopedEnv& = delete;
};

TEST_CASE("check clice::Argument", "argument") {
    SECTION("test flag") {
        auto cliOpt1 = clice::Argument{ .args   = "--flag1",};

        SECTION("no parse, no option set") {
            CHECK(!cliOpt1);
        }

        SECTION("parse, but no --flag1, no option set") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(!cliOpt1);
        }

        SECTION("parse with --flag1 set") {
            auto args = std::vector<std::string_view>{"app", "--flag1"};
            clice::parse(args);
            CHECK(cliOpt1);
        }

        static_assert(!dereferenceable<decltype(cliOpt1)>, "check that cliOpt1 can not be dereferenced");
    }

    SECTION("test single value option - int") {
        auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                        .value  = int{7}};

        SECTION("no parse: no option set") {
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == 7); // should have the default value
        }

        SECTION("parse: but no --opt1 option set") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == 7); // should have the default value
        }

        SECTION("parse with --opt1 option") {
            auto args = std::vector<std::string_view>{"app", "--opt1", "12"};
            clice::parse(args);
            CHECK(cliOpt1);
            CHECK(*cliOpt1 == 12);
        }

        static_assert(dereferenceable<decltype(cliOpt1)>, "check that cliOpt1 can be dereferenced");
    }
    SECTION("test single value option - int -- negative number") {
        auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                        .value  = int{7}};

        SECTION("no parse: no option set") {
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == 7); // should have the default value
        }

        SECTION("parse: but no --opt1 option set") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == 7); // should have the default value
        }

        SECTION("parse with --opt1 option") {
            auto args = std::vector<std::string_view>{"app", "--opt1", "-12"};
            clice::parse(args);
            CHECK(cliOpt1);
            CHECK(*cliOpt1 == -12);
        }

        static_assert(dereferenceable<decltype(cliOpt1)>, "check that cliOpt1 can be dereferenced");
    }

    SECTION("test single value option - std::string") {
        auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                        .value  = std::string{"foo"}};

        SECTION("no parse: no option set") {
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == "foo"); // should have the default value
        }

        SECTION("parse: but no --opt1 option set") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == "foo"); // should have the default value
        }

        SECTION("parse with --opt1 option") {
            auto args = std::vector<std::string_view>{"app", "--opt1", "bar"};
            clice::parse(args);
            CHECK(cliOpt1);
            CHECK(*cliOpt1 == "bar");
        }

        static_assert(dereferenceable<decltype(cliOpt1)>, "check that cliOpt1 can be dereferenced");
    }

    SECTION("test multi value option - int") {
        SECTION("parse with --opt1 option - no values") {
            auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                            .value  = std::vector<int>{}};


            auto args = std::vector<std::string_view>{"app", "--opt1"};
            clice::parse(args);
            CHECK(cliOpt1);
            CHECK(*cliOpt1 == std::vector<int>{});
        }

        SECTION("parse with --opt1 option - single value") {
            auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                            .value  = std::vector<int>{}};


            auto args = std::vector<std::string_view>{"app", "--opt1", "3"};
            clice::parse(args);
            CHECK(cliOpt1);
            CHECK(*cliOpt1 == std::vector<int>{3});
        }

        SECTION("parse with --opt1 option - two values") {
            auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                            .value  = std::vector<int>{}};


            auto args = std::vector<std::string_view>{"app", "--opt1", "3", "5"};
            clice::parse(args);
            CHECK(cliOpt1);
            CHECK(*cliOpt1 == std::vector<int>{3, 5});
        }

        SECTION("parse with --opt1 option - many values") {
            auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                            .value  = std::vector<int>{}};


            auto args = std::vector<std::string_view>{"app", "--opt1", "3", "5", "7", "100", "1000", "2", "-7"};
            clice::parse(args);
            CHECK(cliOpt1);
            CHECK(*cliOpt1 == std::vector<int>{3, 5, 7, 100, 1000, 2, -7});
        }
    }

    SECTION("test position argument") {
        auto cliOpt1 = clice::Argument{ .value  = int{7}};

        SECTION("no parse: no option set") {
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == 7); // should have the default value
        }

        SECTION("parse: but no --opt1 option set") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == 7); // should have the default value
        }

        SECTION("parse with --opt1 option") {
            auto args = std::vector<std::string_view>{"app", "12"};
            clice::parse(args);
            CHECK(cliOpt1);
            CHECK(*cliOpt1 == 12);
        }

        static_assert(dereferenceable<decltype(cliOpt1)>, "check that cliOpt1 can be dereferenced");
    }

    SECTION("test position argument - but it also takes an environment variable") {
        auto cliOpt1 = clice::Argument{ .env   = {"MY_ENV"},
                                        .value = int{7},
        };

        SECTION("no parse: no option set") {
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == 7); // should have the default value
        }

        SECTION("parse: but no --opt1 option set") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(!cliOpt1);
            CHECK(*cliOpt1 == 7); // should have the default value
        }

        SECTION("parse with --opt1 option") {
            auto args = std::vector<std::string_view>{"app", "12"};
            clice::parse(args);
            CHECK(cliOpt1);
            CHECK(*cliOpt1 == 12);
        }

        static_assert(dereferenceable<decltype(cliOpt1)>, "check that cliOpt1 can be dereferenced");
    }

    SECTION("flag set via environment variable") {
        auto cliFlag = clice::Argument{ .args = "--flag",
                                        .env  = {"CLICE_TEST_FLAG"},
        };
        auto args = std::vector<std::string_view>{"app"};

        SECTION("env not set") {
            clice::parse(args);
            CHECK(!cliFlag);
        }

        SECTION("true-like values set the flag") {
            for (auto v : {"1", "true", "TRUE", "yes"}) {
                INFO(v);
                auto env = ScopedEnv{"CLICE_TEST_FLAG", v};
                auto cliFlag2 = clice::Argument{ .args = "--flag2",
                                                 .env  = {"CLICE_TEST_FLAG"},
                };
                clice::parse(args);
                CHECK(cliFlag2);
            }
        }

#ifndef _WIN32 // windows can't store empty environment variables
        SECTION("empty value sets the flag") {
            auto env = ScopedEnv{"CLICE_TEST_FLAG", ""};
            clice::parse(args);
            CHECK(cliFlag);
        }
#endif

        SECTION("false-like values leave the flag unset") {
            for (auto v : {"0", "false", "no"}) {
                INFO(v);
                auto env = ScopedEnv{"CLICE_TEST_FLAG", v};
                auto cliFlag2 = clice::Argument{ .args = "--flag2",
                                                 .env  = {"CLICE_TEST_FLAG"},
                };
                clice::parse(args);
                CHECK(!cliFlag2);
            }
        }

        SECTION("invalid value is reported") {
            auto env = ScopedEnv{"CLICE_TEST_FLAG", "maybe"};
            CHECK_THROWS_WITH(clice::parse(args),
                              "environment variable CLICE_TEST_FLAG: invalid boolean specifier \"maybe\"");
        }
    }

    SECTION("required arguments can be given via environment variable") {
        auto args = std::vector<std::string_view>{"app"};

        SECTION("required option") {
            auto cliOpt = clice::Argument{ .args  = "--n",
                                           .env   = {"CLICE_TEST_N"},
                                           .value = int{1},
                                           .tags  = {"required"},
            };
            SECTION("env set") {
                auto env = ScopedEnv{"CLICE_TEST_N", "5"};
                clice::parse(args);
                CHECK(cliOpt);
                CHECK(*cliOpt == 5);
            }
            SECTION("env not set") {
                CHECK_THROWS_WITH(clice::parse(args), Catch::Matchers::ContainsSubstring("\"--n\" is a required parameter"));
            }
        }

        SECTION("required flag") {
            auto cliFlag = clice::Argument{ .args = "--flag",
                                            .env  = {"CLICE_TEST_FLAG"},
                                            .tags = {"required"},
            };
            SECTION("env set") {
                auto env = ScopedEnv{"CLICE_TEST_FLAG", "1"};
                clice::parse(args);
                CHECK(cliFlag);
            }
            SECTION("env set to false-like value") {
                auto env = ScopedEnv{"CLICE_TEST_FLAG", "0"};
                CHECK_THROWS_WITH(clice::parse(args), Catch::Matchers::ContainsSubstring("\"--flag\" is a required parameter"));
            }
        }

        SECTION("required child option") {
            auto cliParent = clice::Argument{ .args = "cmd" };
            auto cliChild  = clice::Argument{ .parent = &cliParent,
                                              .args   = "--n",
                                              .env    = {"CLICE_TEST_N"},
                                              .value  = int{1},
                                              .tags   = {"required"},
            };
            auto argsCmd = std::vector<std::string_view>{"app", "cmd"};
            SECTION("env set") {
                auto env = ScopedEnv{"CLICE_TEST_N", "5"};
                clice::parse(argsCmd);
                CHECK(cliParent);
                CHECK(*cliChild == 5);
            }
            SECTION("env not set") {
                CHECK_THROWS_WITH(clice::parse(argsCmd), Catch::Matchers::ContainsSubstring("\"--n\" is required (enforced by \"cmd\")"));
            }
        }
    }

    SECTION("env-only flag does not consume positional arguments") {
        auto cliFlag = clice::Argument{ .env = {"CLICE_TEST_FLAG"} };
        auto cliPos  = clice::Argument{ .value = int{0} };

        auto env  = ScopedEnv{"CLICE_TEST_FLAG", "1"};
        auto args = std::vector<std::string_view>{"app", "12"};
        clice::parse(args);
        CHECK(cliFlag);
        CHECK(cliPos);
        CHECK(*cliPos == 12);
    }

    SECTION("splitting arguments") {
        auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                        .value  = std::vector<int>{}};


        auto args = std::vector<std::string_view>{"app", "--opt1", "-15"};
        clice::parse(args, /*.allowDashCombi=*/true);
        CHECK(cliOpt1);
        CHECK(*cliOpt1 == std::vector<int>{-15});
    }

    SECTION("splitting arguments - combined flags") {
        auto cliA = clice::Argument{ .args = "-a" };
        auto cliB = clice::Argument{ .args = "-b" };

        auto args = std::vector<std::string_view>{"app", "-ab"};
        clice::parse(args, /*.allowDashCombi=*/true);
        CHECK(cliA);
        CHECK(cliB);
    }

    SECTION("splitting arguments - an option with a value must be last") {
        auto cliA = clice::Argument{ .args = "-a", .value = std::string{} };
        auto cliB = clice::Argument{ .args = "-b" };

        SECTION("last, takes the next word") {
            auto args = std::vector<std::string_view>{"app", "-ba", "x"};
            clice::parse(args, /*.allowDashCombi=*/true);
            CHECK(cliA);
            CHECK(*cliA == "x");
            CHECK(cliB);
        }
        SECTION("not last, is not split") {
            auto args = std::vector<std::string_view>{"app", "-ab"};
            CHECK_THROWS_WITH(clice::parse(args, /*.allowDashCombi=*/true),
                              "unexpected cli argument \"-ab\"");
            CHECK(*cliA == "");
            CHECK(!cliB);
        }
    }

    SECTION("splitting arguments - single dash option is not split") {
        auto cliA      = clice::Argument{ .args = "-a" };
        auto cliOption = clice::Argument{ .args = "-option" };

        auto args = std::vector<std::string_view>{"app", "-option"};
        clice::parse(args, /*.allowDashCombi=*/true);
        CHECK(!cliA);
        CHECK(cliOption);
    }

    SECTION("splitting arguments - unknown arguments are reported") {
        auto cliA = clice::Argument{ .args = "-a" };

        auto args = std::vector<std::string_view>{"app", "-axyz"};
        CHECK_THROWS_WITH(clice::parse(args, /*.allowDashCombi=*/true),
                          "unexpected cli argument \"-axyz\"");
        CHECK(!cliA);
    }

    SECTION("splitting arguments - split args survive in unprocessedParameters") {
        auto cliA = clice::Argument{ .args = "-a" };
        auto cliB = clice::Argument{ .args = "-b" };

        auto unprocessed = std::vector<std::string_view>{};
        {
            auto args = std::vector<std::string_view>{"app", "--unknown", "-ab"};
            clice::parse(args, /*.allowDashCombi=*/true, &unprocessed);
        }
        // views must still be valid after parse() returned
        CHECK(unprocessed == std::vector<std::string_view>{"--unknown", "-a", "-b"});
        CHECK(!cliA);
        CHECK(!cliB);
    }

    SECTION("arguments with magnitude suffix") {
        auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                        .value  = std::vector<size_t>{}};


        auto args = std::vector<std::string_view>{"app", "--opt1", "15M", "16k", "16ki", "1'024Mi"};
        clice::parse(args);
        CHECK(cliOpt1);
        CHECK(*cliOpt1 == std::vector<size_t>{15*1000*1000, 16*1000, 16*1024, 1024ull * 1024 * 1024});
    }

    SECTION("arguments with magnitude suffix - floats") {
        auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                        .value  = std::vector<double>{}};


        auto args = std::vector<std::string_view>{"app", "--opt1", "15M", "16k", "16ki", "1'024Gi", "10m", "20.2u", "1.25n"};
        clice::parse(args);
        CHECK(cliOpt1);
        auto expected = std::vector<double>{15*1000*1000, 16*1000, 16*1024, 1024ull * 1024 * 1024 * 1024, 0.01, 0.0000202, 0.00000000125};
        REQUIRE(cliOpt1->size() == expected.size());
        for (size_t i{0}; i < expected.size(); ++i) {
            INFO(i);
            INFO(expected[i] - cliOpt1->at(i));
            CHECK(expected[i] == cliOpt1->at(i));
        }
    }

    SECTION("arguments with magnitude suffix - floats with unit suffix") {
        auto cliOpt1 = clice::Argument{ .args   = "--time",
                                        .value  = std::vector<double>{},
                                        .suffix = "s"
                                        };


        auto args = std::vector<std::string_view>{"app", "--time", "15Ms", "16ks", "16kis", "1'024Gis", "10ms", "20.2us", "1.25ns"};
        clice::parse(args);
        CHECK(cliOpt1);
        auto expected = std::vector<double>{15*1000*1000, 16*1000, 16*1024, 1024ull * 1024 * 1024 * 1024, 0.01, 0.0000202, 0.00000000125};
        REQUIRE(cliOpt1->size() == expected.size());
        for (size_t i{0}; i < expected.size(); ++i) {
            INFO(i);
            INFO(expected[i] - cliOpt1->at(i));
            CHECK(expected[i] == cliOpt1->at(i));
        }
    }

    SECTION("integers - format") {
        using clice::parseFromString;
        CHECK(parseFromString<int>("010") == 10);  // decimal, not octal
        CHECK(parseFromString<int>("08") == 8);
        CHECK(parseFromString<int>("0x1F") == 31);
        CHECK(parseFromString<int>("0X1f") == 31);
        CHECK(parseFromString<int>("0b101") == 5);
        CHECK(parseFromString<int>("-0x10") == -16);
        CHECK(parseFromString<int>("+5") == 5);
        CHECK(parseFromString<int>("-5") == -5);
        CHECK(parseFromString<int>("1'000") == 1000);
        CHECK(parseFromString<int>("-2k") == -2000);
        CHECK(parseFromString<unsigned>("-0") == 0);

        for (auto v : {"", "abc", "-", "+", "0x", "0b2", "--5", "5 "}) {
            INFO(v);
            CHECK_THROWS_WITH(parseFromString<int>(v), Catch::Matchers::ContainsSubstring("not a valid integer")
                                                    || Catch::Matchers::ContainsSubstring("unknown integer suffix"));
        }
        CHECK_THROWS_WITH(parseFromString<int>("12q"), "unknown integer suffix \"12q\"");
    }

    SECTION("integers - range checks") {
        using clice::parseFromString;
        CHECK(parseFromString<uint8_t>("255") == 255);
        CHECK(parseFromString<int8_t>("127") == 127);
        CHECK(parseFromString<int8_t>("-128") == -128);
        CHECK(parseFromString<uint64_t>("18446744073709551615") == std::numeric_limits<uint64_t>::max());
        CHECK(parseFromString<int64_t>("9223372036854775807") == std::numeric_limits<int64_t>::max());
        CHECK(parseFromString<int64_t>("-9223372036854775808") == std::numeric_limits<int64_t>::min());
        CHECK(parseFromString<uint64_t>("15Ei") == 15ull << 60);

        CHECK_THROWS_WITH(parseFromString<uint8_t>("300"), "integer \"300\" out of range [0, 255]");
        CHECK_THROWS_WITH(parseFromString<int8_t>("-129"), "integer \"-129\" out of range [-128, 127]");
        CHECK_THROWS(parseFromString<int8_t>("128"));
        CHECK_THROWS(parseFromString<uint8_t>("1k"));
        CHECK_THROWS(parseFromString<unsigned>("-1"));
        CHECK_THROWS(parseFromString<size_t>("-1"));
        CHECK_THROWS(parseFromString<int>("5000000000"));
        CHECK_THROWS(parseFromString<uint64_t>("18446744073709551616"));
        CHECK_THROWS(parseFromString<int64_t>("9223372036854775808"));
        CHECK_THROWS(parseFromString<int64_t>("-9223372036854775809"));
        CHECK_THROWS(parseFromString<uint64_t>("16Ei")); // 2^64, suffix overflow
        CHECK_THROWS(parseFromString<uint64_t>("99999999999999999999"));
    }

    SECTION("enums - parsed via underlying type") {
        enum class EU8   : uint8_t { A = 0, B = 1, C = 255 };
        enum class EI8   : int8_t  { M = -1, Z = 0 };
        enum class EChar : char    { A = 0, B = 65 };
        enum class EInt            { A = 0, B = 2 };
        using clice::parseFromString;

        CHECK(parseFromString<EU8>("1") == EU8::B);   // not '1' == 49
        CHECK(parseFromString<EU8>("255") == EU8::C);
        CHECK(parseFromString<EI8>("-1") == EI8::M);
        CHECK(parseFromString<EChar>("65") == EChar::B);
        CHECK(parseFromString<EInt>("0x2") == EInt::B);

        CHECK_THROWS_WITH(parseFromString<EU8>("256"), "integer \"256\" out of range [0, 255]");
        CHECK_THROWS(parseFromString<EU8>("-1"));
        CHECK_THROWS(parseFromString<EChar>("A"));
        CHECK_THROWS_WITH(parseFromString<EInt>("abc"), "not a valid integer \"abc\"");

        auto cliEnum = clice::Argument{ .args = "--e", .value = EU8::A };
        auto args = std::vector<std::string_view>{"app", "--e", "1"};
        clice::parse(args);
        CHECK(*cliEnum == EU8::B);
    }

    SECTION("integers - range error through clice::Argument") {
        auto cliOpt1 = clice::Argument{ .args = "--n", .value = uint8_t{0} };
        auto args = std::vector<std::string_view>{"app", "--n", "300"};
        CHECK_THROWS_WITH(clice::parse(args), "integer \"300\" out of range [0, 255]");
    }

    SECTION("floats - exa suffix vs exponent") {
        auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                        .value  = std::vector<double>{}};

        auto args = std::vector<std::string_view>{"app", "--opt1", "1E", "2Ei", "1.5E", "1E3", "1e3", "2E-3", "1E3k", "-.5E"};
        clice::parse(args);
        CHECK(cliOpt1);
        auto expected = std::vector<double>{1e18, 2. * 1024 * 1024 * 1024 * 1024 * 1024 * 1024, 1.5e18, 1e3, 1e3, 2e-3, 1e6, -0.5e18};
        REQUIRE(cliOpt1->size() == expected.size());
        for (size_t i{0}; i < expected.size(); ++i) {
            INFO(i);
            CHECK(expected[i] == cliOpt1->at(i));
        }
    }

    SECTION("floats - invalid values") {
        auto cliOpt1 = clice::Argument{ .args   = "--opt1",
                                        .value  = double{}};

        for (auto v : {"abc", ".", "-", "E", "1Ex"}) {
            INFO(v);
            auto args = std::vector<std::string_view>{"app", "--opt1", v};
            CHECK_THROWS(clice::parse(args));
        }
    }

    SECTION("callbacks") {
        // note: callbacks with invalid signatures (e.g. cb(int, int)) are rejected at compile time
        int calledFlag{};
        int calledNoArg{};
        int receivedValue{};
        auto cliFlag  = clice::Argument{ .args = "--flag",
                                         .cb   = [&]() { ++calledFlag; } };
        auto cliNoArg = clice::Argument{ .args  = "--a",
                                         .value = int{0},
                                         .cb    = [&]() { ++calledNoArg; } };
        auto cliValue = clice::Argument{ .args  = "--b",
                                         .value = int{0},
                                         .cb    = [&](int v) { receivedValue = v; } };

        SECTION("not given, callbacks not called") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(calledFlag == 0);
            CHECK(calledNoArg == 0);
            CHECK(receivedValue == 0);
        }
        SECTION("given, callbacks called") {
            auto args = std::vector<std::string_view>{"app", "--flag", "--a", "3", "--b", "7"};
            clice::parse(args);
            CHECK(calledFlag == 1);
            CHECK(calledNoArg == 1);
            CHECK(receivedValue == 7);
        }
    }

    SECTION("arguments as children") {
        auto cliOptA = clice::Argument {
            .args = "--parent",
        };
        auto cliOptB = clice::Argument {
            .parent = &cliOptA,
            .args   = "--opt",
            .value  = std::string{},
        };


        auto args = std::vector<std::string_view>{"app", "--parent", "--opt", "blub"};
        clice::parse(args);
        CHECK(cliOptA);
        CHECK(cliOptB);
    }

    SECTION("dynamic parameters") {
        auto cliOptA = clice::Argument {
            .args = "--parent",
        };

        auto cliOptLoad = clice::Argument {
            .args = "--load",
            .cb   = [&]() {
                static auto cliOptB = clice::Argument {
                    .parent = &cliOptA,
                    .args   = "--opt",
                    .value  = std::string{},
                };
            }
        };


        auto args = std::vector<std::string_view>{"app", "--load", "--parent", "--opt", "blub"};
        auto unprocessed = std::vector<std::string_view>{};
        unprocessed.emplace_back("app");
        clice::parse(args, /*.allowDashCombi=*/false, &unprocessed);
        CHECK(cliOptA);
        CHECK(cliOptLoad);
    }

}

TEST_CASE("check clice regressions", "regression") {
    SECTION("lazy value (.value is a callable) given on the command line") {
        auto cliAuto = clice::Argument{ .args  = "--auto",
                                        .value = []() { return int{1}; },
        };
        auto cliFlag = clice::Argument{ .args = "--flag" };

        SECTION("not given, falls back to callable") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(!cliAuto);
            CHECK(*cliAuto == 1);
        }
        SECTION("given with value") {
            auto args = std::vector<std::string_view>{"app", "--auto", "5"};
            clice::parse(args);
            CHECK(cliAuto);
            CHECK(*cliAuto == 5);
        }
        SECTION("given with value, followed by another option") {
            auto args = std::vector<std::string_view>{"app", "--auto", "5", "--flag"};
            clice::parse(args);
            CHECK(*cliAuto == 5);
            CHECK(cliFlag);
        }
        SECTION("given without value") {
            auto args = std::vector<std::string_view>{"app", "--auto"};
            CHECK_THROWS_WITH(clice::parse(args), Catch::Matchers::ContainsSubstring("is missing a value"));
        }
    }

    SECTION("child environment variable is ignored if parent is not given") {
        auto cbRan     = false;
        auto cliParent = clice::Argument{ .args = "cmd" };
        auto cliChild  = clice::Argument{ .parent = &cliParent,
                                          .args   = "--n",
                                          .env    = {"CLICE_TEST_N"},
                                          .value  = int{1},
                                          .cb     = [&](int) { cbRan = true; },
        };
        auto env = ScopedEnv{"CLICE_TEST_N", "5"};

        SECTION("parent not given") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(!cliParent);
            CHECK(!cliChild);
            CHECK(*cliChild == 1);
            CHECK(!cbRan);
        }
        SECTION("parent given") {
            auto args = std::vector<std::string_view>{"app", "cmd"};
            clice::parse(args);
            CHECK(cliParent);
            CHECK(cliChild);
            CHECK(*cliChild == 5);
            CHECK(cbRan);
        }
        SECTION("parent and child given, command line wins") {
            auto args = std::vector<std::string_view>{"app", "cmd", "--n", "7"};
            clice::parse(args);
            CHECK(*cliChild == 7);
        }
    }

    SECTION("command line overwrites environment variable for list values") {
        auto cliList = clice::Argument{ .args  = "--xs",
                                        .env   = {"CLICE_TEST_XS"},
                                        .value = std::vector<int>{},
        };
        auto env = ScopedEnv{"CLICE_TEST_XS", "1"};

        SECTION("only env") {
            auto args = std::vector<std::string_view>{"app"};
            clice::parse(args);
            CHECK(*cliList == std::vector<int>{1});
        }
        SECTION("env and command line") {
            auto args = std::vector<std::string_view>{"app", "--xs", "2", "3"};
            clice::parse(args);
            CHECK(*cliList == std::vector<int>{2, 3});
        }
    }

    SECTION("help page lists environment variables of children") {
        auto cliParent = clice::Argument{ .args = "cmd" };
        auto cliChild  = clice::Argument{ .parent = &cliParent,
                                          .args   = "--child",
                                          .env    = {"CLICE_TEST_CHILD_ENV"},
                                          .value  = int{1},
        };
        auto cliGrandChild = clice::Argument{ .parent = &cliChild,
                                              .args   = "--grandchild",
                                              .env    = {"CLICE_TEST_GRANDCHILD_ENV"},
                                              .value  = int{1},
        };
        auto help = clice::generateHelp();
        auto envSection = help.substr(help.find("Environment Variables:"));
        CHECK_THAT(envSection, Catch::Matchers::ContainsSubstring("CLICE_TEST_CHILD_ENV"));
        CHECK_THAT(envSection, Catch::Matchers::ContainsSubstring("CLICE_TEST_GRANDCHILD_ENV"));
    }

    SECTION("help page shows char default as character") {
        auto cliSep = clice::Argument{ .args  = "--sep",
                                       .value = 'a',
        };
        auto help = clice::generateHelp();
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("(default: a)"));
        CHECK_THAT(help, !Catch::Matchers::ContainsSubstring("(default: 97)"));
    }

    SECTION("missing value message names the option") {
        auto cliOut = clice::Argument{ .args  = "--out",
                                       .value = std::string{},
        };
        auto cliIn  = clice::Argument{ .args  = "--in",
                                       .id    = "FILE",
                                       .value = std::string{},
        };
        SECTION("without id") {
            auto args = std::vector<std::string_view>{"app", "--out"};
            CHECK_THROWS_WITH(clice::parse(args), "option \"--out\" is missing a value");
        }
        SECTION("with id") {
            auto args = std::vector<std::string_view>{"app", "--in"};
            CHECK_THROWS_WITH(clice::parse(args), "option \"FILE\" \"--in\" is missing a value");
        }
    }

    SECTION("required argument messages name the argument") {
        auto args = std::vector<std::string_view>{"app"};
        SECTION("named option without id") {
            auto cliFile = clice::Argument{ .args  = "--file",
                                            .value = std::string{},
                                            .tags  = {"required"},
            };
            CHECK_THROWS_WITH(clice::parse(args), "option \"--file\" is a required parameter");
        }
        SECTION("positional argument without id") {
            auto cliInput = clice::Argument{ .value = std::string{},
                                             .tags  = {"required"},
            };
            CHECK_THROWS_WITH(clice::parse(args), "option STRING is a required parameter");
        }
        SECTION("positional child of a command") {
            auto cliCmd   = clice::Argument{ .args = "cmd" };
            auto cliInput = clice::Argument{ .parent = &cliCmd,
                                             .value  = std::string{},
                                             .tags   = {"required"},
            };
            auto cmdArgs = std::vector<std::string_view>{"app", "cmd"};
            CHECK_THROWS_WITH(clice::parse(cmdArgs), "option STRING is required (enforced by \"cmd\")");
        }
    }

    SECTION("empty argv is parsed as a program without a name") {
        auto cliFlag = clice::Argument{ .args = "--flag" };
        CHECK_NOTHROW(clice::parse(0, nullptr));
        CHECK(clice::argv0.empty());
        CHECK(!cliFlag);
    }

    SECTION("help page lists mapping keys in declaration order") {
        auto cliMode = clice::Argument{ .args    = "--mode",
                                        .value   = int{0},
                                        .mapping = {{{"zeta", 0}, {"alpha", 1}, {"mid", 2}}},
        };
        auto help = clice::generateHelp();
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("[zeta|alpha|mid]"));
    }

    SECTION("help page shows small floating-point defaults exactly") {
        auto cliEps = clice::Argument{ .args  = "--eps",
                                       .value = 1e-9,
        };
        auto help = clice::generateHelp();
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("(default: 1e-09)"));
    }

    SECTION("help page indents positional arguments under their command") {
        auto cliRun  = clice::Argument{ .args = "run" };
        auto cliPos  = clice::Argument{ .parent = &cliRun,
                                        .value  = std::string{},
        };
        auto cliDeep = clice::Argument{ .parent = &cliPos,
                                        .args   = "--deep",
        };
        auto help = clice::generateHelp();
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("\n  STRING "));
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("\n    --deep "));
    }

    SECTION("invalid value from an environment variable names the variable") {
        auto cliN = clice::Argument{ .args  = "--n",
                                     .env   = {"CLICE_TEST_N"},
                                     .value = int{0},
        };
        auto env  = ScopedEnv{"CLICE_TEST_N", "abc"};
        auto args = std::vector<std::string_view>{"app"};
        CHECK_THROWS_WITH(clice::parse(args), "environment variable CLICE_TEST_N: not a valid integer \"abc\"");
    }

    SECTION("multi-value option stops at a known command") {
        auto cliInts  = clice::Argument{ .args  = "--ints",
                                         .value = std::vector<int>{},
        };
        auto cliNames = clice::Argument{ .args  = "--names",
                                         .value = std::vector<std::string>{},
        };
        auto cliAdd   = clice::Argument{ .args = "add" };
        SECTION("command after the values") {
            auto args = std::vector<std::string_view>{"app", "--ints", "1", "2", "add"};
            clice::parse(args);
            CHECK(*cliInts == std::vector<int>{1, 2});
            CHECK(cliAdd);
        }
        SECTION("-- passes a command name as a value") {
            auto args = std::vector<std::string_view>{"app", "--names", "--", "add"};
            clice::parse(args);
            CHECK(*cliNames == std::vector<std::string>{"add"});
            CHECK(!cliAdd);
        }
    }

    SECTION("-- turns option and command names into values") {
        auto cliN   = clice::Argument{ .args = "--n", .value = 0 };
        auto cliCmd = clice::Argument{ .args = "cmd" };
        auto cliReq = clice::Argument{ .parent = &cliCmd, .args = "--req", .value = std::string{} };
        auto cliPos = clice::Argument{ .value = std::string{} };

        SECTION("option name") {
            auto args = std::vector<std::string_view>{"app", "--", "--n"};
            clice::parse(args);
            CHECK(!cliN);
            CHECK(*cliPos == "--n");
        }
        SECTION("command name") {
            auto args = std::vector<std::string_view>{"app", "--", "cmd"};
            clice::parse(args);
            CHECK(!cliCmd);
            CHECK(*cliPos == "cmd");
        }
        SECTION("child option name") {
            auto args = std::vector<std::string_view>{"app", "cmd", "--req", "x", "--", "--req"};
            clice::parse(args);
            CHECK(*cliReq == "x");
            CHECK(*cliPos == "--req");
        }
        SECTION("value of a waiting option") {
            auto args = std::vector<std::string_view>{"app", "--n", "--", "-5"};
            clice::parse(args);
            CHECK(*cliN == -5);
            CHECK(!cliPos);
        }
    }

    SECTION("mapping can be set to std::nullopt") {
        // compiling this checks that class template argument deduction accepts std::nullopt
        auto cliMode = clice::Argument{ .args    = "--mode",
                                        .value   = int{0},
                                        .mapping = std::nullopt,
        };
        auto args = std::vector<std::string_view>{"app", "--mode", "5"};
        clice::parse(args);
        CHECK(*cliMode == 5);
    }
}

namespace {
// a child declared before its parent: the child is constructed first and must
// be adopted once the parent exists
// (initialized in a constructor like demo_clice_dynamic_options, since MSVC 19.44
// crashes on default member initializers that point to a later member)
struct ModuleWithChildFirst {
    clice::Argument<std::string> opt;
    clice::Argument<> cmd;

    ModuleWithChildFirst()
        : opt{ .parent = &cmd,
               .args   = "--opt",
               .value  = std::string{},
        }
        , cmd{ .args = "mod" }
    {}
};

// argv for clice::Parse, which takes argc/argv instead of string_views
struct Argv {
    std::vector<std::string> strings;
    std::vector<char const*> ptrs;
    Argv(std::initializer_list<std::string> list)
        : strings{list}
    {
        for (auto const& s : strings) {
            ptrs.push_back(s.c_str());
        }
    }
    auto args() const -> std::tuple<int, char const* const*> {
        return {static_cast<int>(ptrs.size()), ptrs.data()};
    }
};
}

TEST_CASE("check clice::Argument details", "argument") {
    SECTION("a child constructed before its parent is adopted") {
        ModuleWithChildFirst mod;
        auto args = std::vector<std::string_view>{"app", "mod", "--opt", "x"};
        clice::parse(args);
        CHECK(mod.cmd);
        CHECK(*mod.opt == "x");
    }

    SECTION("two arguments with the same name are rejected") {
        auto cliA = clice::Argument{ .args = {"--same", "-s"} };
        CHECK_THROWS_WITH((clice::Argument{ .args = "--same" }),
                          "two options register the same option/flag \"--same\"");

        auto cliCmd   = clice::Argument{ .args = "cmd" };
        auto cliChild = clice::Argument{ .parent = &cliCmd, .args = "--child" };
        CHECK_THROWS_WITH((clice::Argument{ .parent = &cliCmd, .args = "--child" }),
                          "two options register the same option/flag \"--child\"");

        // a failed registration leaves no trace, the name can still be parsed
        auto args = std::vector<std::string_view>{"app", "--same", "cmd", "--child"};
        clice::parse(args);
        CHECK(cliA);
        CHECK(cliChild);
    }

    SECTION("mapping rejects unknown values") {
        enum class Color { Red, Green };
        auto cliLevel = clice::Argument{ .args    = "--level",
                                         .value   = int{0},
                                         .mapping = {{{"low", 1}, {"high", 2}}},
        };
        auto cliName  = clice::Argument{ .args    = "--name",
                                         .value   = std::string{},
                                         .mapping = {{{"short", "s"}, {"long", "l"}}},
        };
        auto cliColor = clice::Argument{ .args    = "--color",
                                         .value   = Color::Red,
                                         .mapping = {{{"red", Color::Red}, {"green", Color::Green}}},
        };
        SECTION("valid values") {
            auto args = std::vector<std::string_view>{"app", "--level", "high", "--name", "long", "--color", "green"};
            clice::parse(args);
            CHECK(*cliLevel == 2);
            CHECK(*cliName == "l");
            CHECK(*cliColor == Color::Green);
        }
        SECTION("arithmetic value") {
            auto args = std::vector<std::string_view>{"app", "--level", "mid"};
            CHECK_THROWS_WITH(clice::parse(args), "invalid value \"mid\". Valid values are: [ low, high ]");
        }
        SECTION("string value") {
            auto args = std::vector<std::string_view>{"app", "--name", "medium"};
            CHECK_THROWS_WITH(clice::parse(args), "invalid value \"medium\". Valid values are: [ short, long ]");
        }
        SECTION("enum value") {
            auto args = std::vector<std::string_view>{"app", "--color", "blue"};
            CHECK_THROWS_WITH(clice::parse(args), "invalid value \"blue\". Valid values are: [ red, green ]");
        }
    }

    SECTION("a list can't use a mapping") {
        auto cliList = clice::Argument{ .args    = "--list",
                                        .value   = std::vector<std::string>{},
                                        .mapping = {{{"a", std::vector<std::string>{"x"}}}},
        };
        auto args = std::vector<std::string_view>{"app", "--list", "a"};
        CHECK_THROWS_WITH(clice::parse(args), "Type can't use mapping");
    }

    SECTION("suffix is required") {
        auto cliTime  = clice::Argument{ .args = "--time",  .value = int{0}, .suffix = "s" };
        auto cliTimes = clice::Argument{ .args = "--times", .value = std::vector<int>{}, .suffix = "s" };
        SECTION("given") {
            auto args = std::vector<std::string_view>{"app", "--time", "5s", "--times", "1s", "2ks"};
            clice::parse(args);
            CHECK(*cliTime == 5);
            CHECK(*cliTimes == std::vector<int>{1, 2000});
        }
        SECTION("missing on a single value") {
            auto args = std::vector<std::string_view>{"app", "--time", "5"};
            CHECK_THROWS_WITH(clice::parse(args), "expected the suffix \"s\"");
        }
        SECTION("missing on a list value") {
            auto args = std::vector<std::string_view>{"app", "--times", "1s", "2"};
            CHECK_THROWS_WITH(clice::parse(args), "expected the suffix \"s\"");
        }
    }

    SECTION("default values as shown on the help page") {
        enum class E { A = 0, B = 3 };
        auto toString = [](auto const& cli) { return cli.storage.arg.toString(); };

        auto cliFlag     = clice::Argument{ .args = "--flag" };
        auto cliBool     = clice::Argument{ .args = "--bool", .value = false };
        auto cliBoolMap  = clice::Argument{ .args = "--bool-map", .value = false,
                                            .mapping = {{{"on", true}, {"off", false}}} };
        auto cliIntMap   = clice::Argument{ .args = "--int-map", .value = int{7},
                                            .mapping = {{{"one", 1}, {"two", 2}}} };
        auto cliString   = clice::Argument{ .args = "--string", .value = std::string{"x"} };
        auto cliPath     = clice::Argument{ .args = "--path", .value = std::filesystem::path{"a.txt"} };
        auto cliPathNone = clice::Argument{ .args = "--path-none", .value = std::filesystem::path{} };
        auto cliPathMap  = clice::Argument{ .args = "--path-map", .value = std::filesystem::path{"/tmp"},
                                            .mapping = {{{"tmp", std::filesystem::path{"/tmp"}}}} };
        auto cliEnum     = clice::Argument{ .args = "--enum", .value = E::B };
        auto cliEnumMap  = clice::Argument{ .args = "--enum-map", .value = E::B,
                                            .mapping = {{{"a", E::A}, {"b", E::B}}} };
        auto cliList     = clice::Argument{ .args = "--list", .value = std::vector<int>{1, 2} };
        auto cliLazy     = clice::Argument{ .args = "--lazy", .value = []() { return 5; } };

        CHECK(toString(cliFlag)     == std::nullopt);
        CHECK(toString(cliBool)     == "false");
        CHECK(toString(cliBoolMap)  == "off");
        CHECK(toString(cliIntMap)   == "unknown"); // the default is no value of the mapping
        CHECK(toString(cliString)   == "x");
        CHECK(toString(cliPath)     == "a.txt");
        CHECK(toString(cliPathNone) == "\"\"");
        CHECK(toString(cliPathMap)  == "tmp");
        CHECK(toString(cliEnum)     == "3");
        CHECK(toString(cliEnumMap)  == "b");
        CHECK(toString(cliList)     == std::nullopt);
        CHECK(toString(cliLazy)     == std::nullopt);
    }
}

TEST_CASE("check help page details", "help") {
    SECTION("value types") {
        auto typeOf = [](auto const& cli) { return clice::typeToString(cli.storage.arg); };
        CHECK(typeOf(clice::Argument{ .args = "--a01", .value = bool{} })         == "[true|false]");
        CHECK(typeOf(clice::Argument{ .args = "--a02", .value = int8_t{} })       == "INT8");
        CHECK(typeOf(clice::Argument{ .args = "--a03", .value = uint8_t{} })      == "UINT8");
        CHECK(typeOf(clice::Argument{ .args = "--a04", .value = int16_t{} })      == "INT16");
        CHECK(typeOf(clice::Argument{ .args = "--a05", .value = uint16_t{} })     == "UINT16");
        CHECK(typeOf(clice::Argument{ .args = "--a06", .value = int32_t{} })      == "INT32");
        CHECK(typeOf(clice::Argument{ .args = "--a07", .value = uint32_t{} })     == "UINT32");
        CHECK(typeOf(clice::Argument{ .args = "--a08", .value = int64_t{} })      == "INT64");
        CHECK(typeOf(clice::Argument{ .args = "--a09", .value = uint64_t{} })     == "UINT64");
        CHECK(typeOf(clice::Argument{ .args = "--a10", .value = float{} })        == "FLOAT");
        CHECK(typeOf(clice::Argument{ .args = "--a11", .value = double{} })       == "DOUBLE");
        CHECK(typeOf(clice::Argument{ .args = "--a12", .value = char{} })         == "CHAR");
        CHECK(typeOf(clice::Argument{ .args = "--a13", .value = std::string{} })  == "STRING");
        CHECK(typeOf(clice::Argument{ .args = "--a14", .value = std::filesystem::path{} }) == "PATH");
        CHECK(typeOf(clice::Argument{ .args = "--l01", .value = std::vector<bool>{} })     == "[true|false]...");
        CHECK(typeOf(clice::Argument{ .args = "--l02", .value = std::vector<int8_t>{} })   == "[INT8]...");
        CHECK(typeOf(clice::Argument{ .args = "--l03", .value = std::vector<uint8_t>{} })  == "[UINT8]...");
        CHECK(typeOf(clice::Argument{ .args = "--l04", .value = std::vector<int16_t>{} })  == "[INT16]...");
        CHECK(typeOf(clice::Argument{ .args = "--l05", .value = std::vector<uint16_t>{} }) == "[UINT16]...");
        CHECK(typeOf(clice::Argument{ .args = "--l06", .value = std::vector<int32_t>{} })  == "[INT32]...");
        CHECK(typeOf(clice::Argument{ .args = "--l07", .value = std::vector<uint32_t>{} }) == "[UINT32]...");
        CHECK(typeOf(clice::Argument{ .args = "--l08", .value = std::vector<int64_t>{} })  == "[INT64]...");
        CHECK(typeOf(clice::Argument{ .args = "--l09", .value = std::vector<uint64_t>{} }) == "[UINT64]...");
        CHECK(typeOf(clice::Argument{ .args = "--l10", .value = std::vector<float>{} })    == "[FLOAT]...");
        CHECK(typeOf(clice::Argument{ .args = "--l11", .value = std::vector<double>{} })   == "[DOUBLE]...");
        CHECK(typeOf(clice::Argument{ .args = "--l12", .value = std::vector<std::string>{} }) == "[STRING]...");
        CHECK(typeOf(clice::Argument{ .args = "--l13", .value = std::vector<std::filesystem::path>{} }) == "[PATH]...");
    }

    SECTION("short tag replaces the value type") {
        auto typeOf = [](auto const& cli) { return clice::typeToString(cli.storage.arg); };
        CHECK(typeOf(clice::Argument{ .args = "--in",  .value = std::string{}, .tags = {"short: FILE"} }) == "FILE");
        CHECK(typeOf(clice::Argument{ .args = "--ins", .value = std::vector<std::string>{}, .tags = {"short: FILE"} }) == "[FILE]...");
    }

    SECTION("required commands are part of every subcommand line") {
        auto cliRun  = clice::Argument{ .args = "run", .tags = {"required"} };
        auto cliStop = clice::Argument{ .args = "stop" };
        auto cliFile = clice::Argument{ .value = std::string{} };
        clice::argv0 = "app";

        auto help = clice::generateHelp();
        INFO(help);
        // the line without a command, then the commands
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("Subcommand usage:\napp run ["));
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("\napp run stop\n"));
        auto subcommands = help.substr(help.find("Subcommand usage:"));
        CHECK_THAT(subcommands, !Catch::Matchers::ContainsSubstring("\napp ["));
    }

    SECTION("required options and positional arguments are part of every subcommand line") {
        auto cliN    = clice::Argument{ .args = "--n", .value = int{0}, .tags = {"required"} };
        auto cliCmd  = clice::Argument{ .args = "cmd" };
        auto cliFile = clice::Argument{ .id = "FILE", .value = std::string{}, .tags = {"required"} };
        clice::argv0 = "app";

        auto help = clice::generateHelp();
        INFO(help);
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("\napp cmd --n INT32 FILE\n"));
    }

    SECTION("ids, positional environment variables and required commands") {
        auto cliRun   = clice::Argument{ .args = "run", .desc = "runs it", .tags = {"required"} };
        auto cliJobs  = clice::Argument{ .parent = &cliRun, .args = "--jobs", .id = "N", .desc = "number of jobs", .value = int{1} };
        auto cliOther = clice::Argument{ .args = "other", .desc = "something else" };
        auto cliFile  = clice::Argument{ .env = {"CLICE_TEST_POS_ENV"}, .id = "FILE", .desc = "input file", .value = std::string{"in.txt"} };
        auto cliLevel = clice::Argument{ .args = "level", .id = "LVL", .desc = "a command with a value", .value = int{3} };

        auto help = clice::generateHelp();
        INFO(help);
        // ids replace the value type, in the synopsis and in the option list
        // (the option list pads the names to a common width, so only the start of a line is checked)
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("[--jobs N]"));
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("\n  --jobs N "));
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("[FILE]"));
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("\nFILE "));
        CHECK_THAT(help, !Catch::Matchers::ContainsSubstring("--jobs INT32"));
        // a command can take a value as well
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("level LVL"));
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("a command with a value (default: 3)"));
        // a required command is part of every subcommand line
        CHECK_THAT(help, Catch::Matchers::ContainsSubstring("run [--jobs N] other"));
        // a positional argument with an environment variable is listed with its description and default
        auto envSection = help.substr(help.find("Environment Variables:"));
        CHECK_THAT(envSection, Catch::Matchers::ContainsSubstring("CLICE_TEST_POS_ENV"));
        CHECK_THAT(envSection, Catch::Matchers::ContainsSubstring("input file (default: in.txt)"));
    }
}

TEST_CASE("check parse details", "parse") {
    SECTION("a symlink named after a command runs that command") {
        auto cliAdd    = clice::Argument{ .args = "add", .symlink = true };
        auto cliStrict = clice::Argument{ .parent = &cliAdd, .args = "--strict" };
        auto args = std::vector<std::string_view>{"/usr/bin/tool-add", "--strict"};
        clice::parse(args);
        CHECK(cliAdd);
        CHECK(cliStrict);
    }

    SECTION("a positional child takes the word after its command") {
        auto cliCmd  = clice::Argument{ .args = "cmd" };
        auto cliName = clice::Argument{ .parent = &cliCmd, .value = std::string{} };
        auto args = std::vector<std::string_view>{"app", "cmd", "value"};
        clice::parse(args);
        CHECK(cliCmd);
        CHECK(*cliName == "value");
    }

    SECTION("-- stops splitting combined flags") {
        auto cliA   = clice::Argument{ .args = "-a" };
        auto cliB   = clice::Argument{ .args = "-b" };
        auto cliPos = clice::Argument{ .value = std::string{} };
        auto args = std::vector<std::string_view>{"app", "-ab", "--", "-ab"};
        clice::parse(args, /*.allowDashCombi=*/true);
        CHECK(cliA);
        CHECK(cliB);
        CHECK(*cliPos == "-ab");
    }

    SECTION("ignore-required callbacks") {
        bool ranHelp{};
        auto cliRequired = clice::Argument{ .args = "--req", .value = int{0}, .tags = {"required"} };
        auto cliInfo     = clice::Argument{ .args = "--info",
                                            .cb   = [&]() { ranHelp = true; },
                                            .cb_priority = 5,
                                            .tags = {"ignore-required"},
        };
        SECTION("run although a required argument is missing") {
            auto args = std::vector<std::string_view>{"app", "--info"};
            CHECK_THROWS_WITH(clice::parse(args), Catch::Matchers::ContainsSubstring("\"--req\" is a required parameter"));
            CHECK(ranHelp);
        }
        SECTION("are blocked by an earlier callback without the tag") {
            auto cliEarly = clice::Argument{ .args = "--early", .cb = []() {}, .cb_priority = 1 };
            auto args = std::vector<std::string_view>{"app", "--early", "--info", "--req", "1"};
            CHECK_THROWS_WITH(clice::parse(args), "option \"--info\" could not run, since option \"--early\" "
                                                  "runs before it and does not have the \"ignore-required\" tag");
            CHECK(!ranHelp);
        }
    }

    SECTION("clice::Parse") {
        auto cliN = clice::Argument{ .args = "--n", .value = int{0} };
        bool ran{};
        auto hasName = [](std::string_view name) {
            return std::ranges::any_of(clice::Register::getInstance().arguments, [&](clice::ArgumentBase const* a) {
                return std::ranges::find(a->args, name) != a->args.end();
            });
        };
        auto argv = Argv{"app", "--n", "3"};

        SECTION("runs .run after parsing") {
            clice::parse(clice::Parse{ .args = argv.args(), .desc = "test", .run = [&]() { ran = true; } });
            CHECK(ran);
            CHECK(*cliN == 3);
        }
        SECTION("helpOpt registers -h and --help while parsing") {
            clice::parse(clice::Parse{ .args = argv.args(), .desc = "test", .helpOpt = true, .catchExceptions = true,
                                       .run  = [&]() {
                                           ran = true;
                                           CHECK(hasName("-h"));
                                           CHECK(hasName("--help"));
                                       } });
            CHECK(ran);
            CHECK(*cliN == 3);
            // the help option is gone after parsing
            CHECK(!hasName("--help"));
        }
        SECTION("helpOpt leaves names alone that the program uses") {
            auto cliH = clice::Argument{ .args = "-h" };
            clice::parse(clice::Parse{ .args = argv.args(), .desc = "test", .helpOpt = true,
                                       .run  = [&]() {
                                           ran = true;
                                           CHECK(hasName("--help"));
                                       } });
            CHECK(ran);
            CHECK(!cliH);
        }
        SECTION("helpOpt does nothing if -h and --help are taken") {
            auto cliHelp = clice::Argument{ .args = {"-h", "--help"} };
            clice::parse(clice::Parse{ .args = argv.args(), .desc = "test", .helpOpt = true, .run = [&]() { ran = true; } });
            CHECK(ran);
            CHECK(!cliHelp);
        }
    }
}

TEST_CASE("check parseFromString details", "parseFromString") {
    using clice::parseFromString;
    using Catch::Matchers::WithinRel;

    SECTION("char") {
        CHECK(parseFromString<char>("x") == 'x');
        CHECK_THROWS_WITH(parseFromString<char>("xy"), "invalid char specifier, must be exactly one char \"xy\"");
        CHECK_THROWS(parseFromString<char>(""));
    }

    SECTION("path") {
        CHECK(parseFromString<std::filesystem::path>("a/b.txt") == std::filesystem::path{"a/b.txt"});
    }

    SECTION("angles") {
        auto pi = std::numbers::pi;
        CHECK_THAT(parseFromString<double>("2rad"),   WithinRel(2.));
        CHECK_THAT(parseFromString<double>("180deg"), WithinRel(pi));
        CHECK_THAT(parseFromString<double>("0.5pi"),  WithinRel(pi / 2));
        CHECK_THAT(parseFromString<double>("1π"),     WithinRel(pi));
        CHECK_THAT(parseFromString<double>("1tau"),   WithinRel(2 * pi));
        CHECK_THAT(parseFromString<double>("1τ"),     WithinRel(2 * pi));
        CHECK_THAT(parseFromString<double>("1kdeg"),  WithinRel(1000. / 180. * pi));
    }

    SECTION("floating-point values out of range") {
        CHECK_THROWS_WITH(parseFromString<double>("1e309"), Catch::Matchers::StartsWith("floating-point number \"1e309\" out of range ["));
        CHECK_THROWS_WITH(parseFromString<float>("-1e39"),  Catch::Matchers::StartsWith("floating-point number \"-1e39\" out of range ["));
    }
}

TEST_CASE("check completion helpers", "completion") {
    SECTION("shellQuote") {
        CHECK(clice::shellQuote("tool") == "'tool'");
        CHECK(clice::shellQuote("my tool") == "'my tool'");
        CHECK(clice::shellQuote("it's") == "'it'\\''s'");
    }
}

#ifdef CLICE_USE_TDL
TEST_CASE("check CWL generation", "cwl") {
    auto cliCount   = clice::Argument{ .args = {"--count", "-c"}, .desc = "a count", .value = int{0} };
    auto cliVerbose = clice::Argument{ .args = "--verbose" };
    auto cliRatio   = clice::Argument{ .args = "--ratio", .value = double{0} };
    auto cliName    = clice::Argument{ .args = "--name", .value = std::string{} };
    auto cliIds     = clice::Argument{ .args = "--ids", .value = std::vector<int>{} };
    auto cliRatios  = clice::Argument{ .args = "--ratios", .value = std::vector<double>{} };
    auto cliNames   = clice::Argument{ .args = "--names", .value = std::vector<std::string>{} };
    auto cliMode    = clice::Argument{ .args = "--mode", .value = int{0}, .mapping = {{{"fast", 0}}} };
    auto cliHelp    = clice::Argument{ .args = "--help" };
    auto cliBig     = clice::Argument{ .args = "--big", .value = char{} }; // not convertible (on every platform), skipped
    auto cliBigPos  = clice::Argument{ .value = char{} };                   // not convertible, skipped
    auto cliX       = clice::Argument{ .args = "-x" };
    auto cliCmd     = clice::Argument{ .args = "cmd", .desc = "a command" };
    auto cliStrict  = clice::Argument{ .parent = &cliCmd, .args = "--strict" };

    auto findNode = [](tdl::Node::Children const& nodes, std::string_view name) -> tdl::Node const* {
        for (auto const& n : nodes) {
            if (n.name == name) return &n;
        }
        return nullptr;
    };

    SECTION("whole tool") {
        auto info = clice::generateCWL({});
        auto const& params = info.params;
        // a missing node fails the test instead of dereferencing a nullptr
        auto nodeNamed = [&](std::string_view name) -> tdl::Node const& {
            INFO("node \"" << name << "\"");
            auto node = findNode(params, name);
            REQUIRE(node);
            return *node;
        };

        CHECK(nodeNamed("count").description == "a count");
        CHECK(std::holds_alternative<tdl::IntValue>(nodeNamed("count").value));
        CHECK(std::holds_alternative<tdl::BoolValue>(nodeNamed("verbose").value));
        CHECK(std::holds_alternative<tdl::DoubleValue>(nodeNamed("ratio").value));
        CHECK(std::holds_alternative<tdl::StringValue>(nodeNamed("name").value));
        CHECK(std::holds_alternative<tdl::IntValueList>(nodeNamed("ids").value));
        CHECK(std::holds_alternative<tdl::DoubleValueList>(nodeNamed("ratios").value));
        CHECK(std::holds_alternative<tdl::StringValueList>(nodeNamed("names").value));
        CHECK(std::holds_alternative<tdl::StringValue>(nodeNamed("mode").value));
        CHECK(findNode(params, "tool-help"));
        CHECK(!findNode(params, "help"));
        CHECK(!findNode(params, "big"));
        CHECK(findNode(params, "x")); // a single dash is removed as well

        auto const& children = std::get<tdl::Node::Children>(nodeNamed("cmd").value);
        CHECK(findNode(children, "strict"));

        auto mapping = std::ranges::find_if(info.cliMapping, [](auto const& m) { return m.referenceName == "count"; });
        REQUIRE(mapping != info.cliMapping.end());
        CHECK(mapping->optionIdentifier == "--count"); // the first name
    }

    SECTION("subtool") {
        auto info = clice::generateCWL({"cmd"});
        REQUIRE(info.params.size() == 1);
        auto const& node = info.params[0];
        CHECK(node.name == "cmd");
        CHECK(node.tags.contains("basecommand"));
        auto const& children = std::get<tdl::Node::Children>(node.value);
        CHECK(findNode(children, "strict"));
    }
}
#endif
