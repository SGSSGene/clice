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
