// SPDX-FileCopyrightText: 2023 Gottlieb+Freitag <info@gottliebtfreitag.de>
// SPDX-License-Identifier: ISC
#pragma once

#include "Argument.h"
#include "generateHelp.h"
#include "printCompletion.h"

#include <array>
#include <cassert>
#include <cstdlib>
#include <fmt/format.h>
#include <iostream>
#include <list>
#include <map>
#include <set>
#include <span>
#include <unordered_set>

namespace clice {

inline void makeCompletionSuggestion(std::vector<ArgumentBase*> const& activeBases, std::string_view arg, bool allTrailing = false) {
    // single completion
    if (activeBases.size() and activeBases.back()->fromString and activeBases.back()->completion and (arg.empty() || arg[0] != '-')) {
        fmt::print("{}", *activeBases.back()->completion);
        return;
    }
    if (activeBases.size() and activeBases.back()->fromString and activeBases.back()->completion_fn and (arg.empty() || arg[0] != '-')) {
        for (auto c : activeBases.back()->completion_fn()) {
            fmt::print("{}\n", c);
        }
        return;
    }
    // a single-value option takes the next word, whatever it is; suggesting
    // option names would only turn them into its value
    if (activeBases.size() and activeBases.back()->fromString and !activeBases.back()->tags.contains("multi")) {
        if (activeBases.back()->type_index == std::type_index(typeid(bool))) {
            fmt::print("false\ntrue\n");
        }
        return;
    }
    // the positional argument that would take the next word, searched in the
    // same order as parse() does: children of the active arguments (innermost
    // first), then the root arguments
    auto nextPositional = [&]() -> ArgumentBase* {
        auto isPositional = [](ArgumentBase* a) {
            return a->args.empty() && a->type_index != std::type_index(typeid(std::nullptr_t)) && a->init;
        };
        for (auto iter = activeBases.rbegin(); iter != activeBases.rend(); ++iter) {
            for (auto child : (*iter)->children) {
                if (isPositional(child)) return child;
            }
        }
        for (auto a : Register::getInstance().arguments) {
            if (isPositional(a)) return a;
        }
        return nullptr;
    }();
    // but an open multi-value option takes the word before any positional
    // argument does (named, or after "--"; see handleToken() in parse())
    auto openMulti = [&]() -> ArgumentBase* {
        for (auto iter = activeBases.rbegin(); iter != activeBases.rend(); ++iter) {
            auto a = *iter;
            if (a->fromString && a->tags.contains("multi") && (!a->args.empty() || allTrailing)) return a;
        }
        return nullptr;
    }();
    auto taker = openMulti ? openMulti : nextPositional;
    // its completion comes first, since the first line may be a hint like " -f "
    if (taker and (allTrailing || arg.empty() || arg[0] != '-')) {
        if (taker->completion) {
            auto c = *taker->completion;
            fmt::print("{}{}", c, c.ends_with('\n') ? "" : "\n");
        } else if (taker->completion_fn) {
            for (auto c : taker->completion_fn()) {
                fmt::print("{}\n", c);
            }
        } else if (taker->type_index == std::type_index(typeid(bool))) {
            fmt::print("false\ntrue\n");
        }
    }
    // after "--" only values are accepted, option names would not be recognized
    if (allTrailing) {
        return;
    }

    auto options = std::vector<std::tuple<std::string, std::string>>{};
    for (auto bases : activeBases) {
        for (auto arg : bases->children) {
            for (auto const& name : arg->args) {
                options.emplace_back(name, arg->desc);
            }
        }
    }
    for (auto arg : Register::getInstance().arguments) {
        for (auto const& name : arg->args) {
            options.emplace_back(name, arg->desc);
        }
    }
    //!TODO maybe we also want to show descriptions?

    std::ranges::sort(options);
    for (auto const& [arg, desc] : options) {
        fmt::print("{}\n", arg);
    }
}

void parse(int argc, char const* const* argv, bool allowDashCombi = false, std::vector<std::string_view>* unprocessedParameters = nullptr);
void parse(std::span<std::string_view> args, bool allowDashCombi = false, std::vector<std::string_view>* unprocessedParameters = nullptr);

// A fixed/static list of all -a...-z, -A...-Z and all other variants (-\0, -\n, -@, etc.).
// It is used to return a single-dash argument.
// Returns a view onto a static "-c" string. The view stays valid for the
// lifetime of the program, so it can safely end up in unprocessedParameters.
inline auto singleDashArg(char c) -> std::string_view {
    static auto const table = [] {
        auto t = std::array<std::array<char, 2>, 256>{};
        for (size_t i{0}; i < t.size(); ++i) {
            t[i] = {'-', static_cast<char>(i)};
        }
        return t;
    }();
    return {table[static_cast<unsigned char>(c)].data(), 2};
}

inline void parseSingleDash(std::span<std::string_view> _args, std::vector<std::string_view>* unprocessedParameters) {
    auto argview = std::vector<std::string_view>{};
    bool allTrailing{false};
    // argv[0] is the program name and must never be split
    if (_args.size() > 0) {
        argview.push_back(_args[0]);
    }
    for (size_t i{1}; i < _args.size(); ++i) {
        auto view = _args[i];
        if (allTrailing
            || view.size() <= 2
            || view[0] != '-'
            || view[1] == '-'
        ) {
            argview.emplace_back(view);
            if (view == "--") {
                allTrailing = true;
            }
        } else {
            // check if the split arguments would exist before splitting:
            auto splitArgs = std::set<std::string>{};
            for (size_t j{1}; j < view.size(); ++j) {
                splitArgs.insert(std::string{"-"} + view[j]);
            }

            // check for each argument whether any option would take it
            auto foundArgs = std::set<std::string>{};
            auto valueArgs = std::set<std::string>{}; // found arguments that take a value
            auto visitAllArguments = std::function<void(std::vector<ArgumentBase*> const&)>{};
            visitAllArguments = [&](auto const& args) {
                for (auto arg : args) {
                    for (auto const& e : arg->args) {
                        if (splitArgs.contains(e)) {
                            foundArgs.insert(e);
                            if (arg->type_index != std::type_index(typeid(std::nullptr_t))) {
                                valueArgs.insert(e);
                            }
                        }
                    }
                    visitAllArguments(arg->children);
                }
            };
            visitAllArguments(Register::getInstance().arguments);

            // Only split if all arguments have been found, otherwise pass the
            // argument through unchanged (e.g. negative numbers like "-15",
            // single dash options like "-option" or unknown arguments that
            // should be reported by parse()).
            // An argument that takes a value may only be the last one, otherwise
            // it would take the next split argument as its value.
            auto valueBeforeLast = false;
            for (size_t j{1}; j+1 < view.size(); ++j) {
                if (valueArgs.contains(std::string{"-"} + view[j])) {
                    valueBeforeLast = true;
                }
            }
            if (foundArgs.size() == splitArgs.size() && !valueBeforeLast) {
                for (size_t j{1}; j < view.size(); ++j) {
                    argview.emplace_back(singleDashArg(view[j]));
                }
            } else {
                argview.emplace_back(view);
            }
        }
    }
    parse(argview, false, unprocessedParameters);
}

inline void parseSingleDash(int _argc, char const* const* _argv, std::vector<std::string_view>* unprocessedParameters) {
    auto args = std::vector<std::string_view>{};
    for (int i{0}; i < _argc; ++i) {
        args.emplace_back(_argv[i]);
    }
    parseSingleDash(args, unprocessedParameters);
}


// a flag is an argument without a value type (it never accepts values)
// which is indicated by its value type being set to std::nullptr_t
inline auto isFlag(ArgumentBase const& arg) -> bool {
    return arg.type_index == std::type_index(typeid(std::nullptr_t));
}

// creates a string like "-i, --input"
inline auto createParameterStrList(std::vector<std::string> const& args) -> std::string {
    auto param = std::string{};
    for (auto const& a : args) {
        param += a + ", ";
    }
    if (param.size() > 1) {
        param.pop_back();
        param.pop_back();
    }
    return param;
}


/**
 * allowDashCombi: allows flags like "-a -b" to be combined to "-ab"
 */

inline void parse(std::span<std::string_view> args, bool allowDashCombi, std::vector<std::string_view>* unprocessedParameters) {
    if (allowDashCombi) {
        parseSingleDash(args, unprocessedParameters);
        return;
    }
    // without any argv entries, parse as a program with an empty name
    auto unnamed = std::vector<std::string_view>{std::string_view{}};
    if (args.empty()) {
        args = unnamed;
    }

    clice::argv0 = args[0];

    // check for symlink (only root arguments are considered), the first match wins
    auto symlinkArg = static_cast<ArgumentBase const*>(nullptr);
    for (auto arg : Register::getInstance().arguments) {
        if (arg->symlink and !arg->args.empty() and std::filesystem::path{argv0}.filename().string().ends_with("-" + arg->args[0])) {
            symlinkArg = arg;
            break;
        }
    }
    // must outlive the rest of parse(), since args may view it
    auto redirectedArguments = std::vector<std::string_view>{};
    if (symlinkArg) {
        // build the redirected list in its own vector, from the original arguments,
        // and only then let args view it
        redirectedArguments.push_back(args[0]);
        redirectedArguments.push_back(symlinkArg->args[0].c_str());
        for (size_t i{1}; i < args.size(); ++i) {
            redirectedArguments.push_back(args[i]);
        }
        args = redirectedArguments;
    }

    if (auto gen = std::getenv("CLICE_GENERATE_COMPLETION"); gen != nullptr) {
        printCompletion(gen);
        exit(0);
    }

    // parse args (argc/argv)
    auto activeBases = std::vector<ArgumentBase*>{}; // current commands whose sub-arguments are of interest

    auto completion = std::getenv("CLICE_COMPLETION") != nullptr;

    auto findRootArg = [&](std::string_view str) -> ArgumentBase* {
        for (auto arg : Register::getInstance().arguments) {
            auto iter = std::find(arg->args.begin(), arg->args.end(), str);
            if (iter != arg->args.end() and arg->init) {
                return arg;
            }
        }
        return nullptr;
    };

    auto findActiveArg = [&](std::string_view str, ArgumentBase* base) -> ArgumentBase* {
        for (auto arg : base->children) {
            auto iter = std::find(arg->args.begin(), arg->args.end(), str);
            if (iter != arg->args.end() and arg->init) {
                return arg;
            }
        }
        return nullptr;
    };


    auto isKnownArg = [&](std::string_view str) {
        if (findRootArg(str)) return true;
        for (auto base : activeBases) {
            if (findActiveArg(str, base)) return true;
        }
        return false;
    };

    bool allTrailing = false;
    for (size_t i{1}; i < args.size(); ++i) {
        // suggest the next possible tokens
        if (completion and i+1 == args.size()) {
            makeCompletionSuggestion(activeBases, std::string_view{args[i]}, allTrailing);
            continue;
        }
        // A "--" marker indicates that all args[i] from now on are interpreted as values
        if (args[i] == "--" and !allTrailing) {
            allTrailing = true;
            continue;
        }

        auto handleToken = [&]() {
            // walk up the active arguments until one has a child with a fitting parameter
            for (size_t j{0}; j < activeBases.size(); ++j) {
                auto const& base = activeBases[activeBases.size()-j-1];
                if (((!args[i].starts_with("-") or allTrailing or !base->tags.contains("multi")) and base->fromString)
                    and (!base->tags.contains("multi") || base->args.size()>0 || allTrailing)
                    and (allTrailing or !base->tags.contains("multi") or !isKnownArg(args[i]))) {
                    base->fromString(args[i]);
                    return;
                }
                // after "--" names are values, never options or commands
                if (auto arg = allTrailing ? nullptr : findActiveArg(args[i], base); arg) {
                    arg->init();
                    activeBases.push_back(arg);
                    return;
                }
            }
            auto arg = allTrailing ? nullptr : findRootArg(args[i]);
            if (arg) {
                arg->init();
                activeBases.push_back(arg);
                return;
            }
            // check if a CLI option without arguments exists
            // first walk up the active arguments
            for (size_t j{0}; j < activeBases.size(); ++j) {
                auto const& base = activeBases[activeBases.size()-j-1];
                for (auto arg : base->children) {
                    if (arg->args.empty() && !isFlag(*arg) && arg->init) {
                        arg->init();
                        if (!arg->tags.contains("multi")) arg->init = nullptr;
                        activeBases.push_back(arg);
                        arg->fromString(args[i]);
                        return;
                    }
                }
            }

            // then check the root arguments
            for (auto arg : Register::getInstance().arguments) {
                if (arg->args.empty() && !isFlag(*arg)) {
                    if (arg->init) {
                        arg->init();
                        if (!arg->tags.contains("multi")) arg->init = nullptr;

                        activeBases.push_back(arg);
                        arg->fromString(args[i]);
                        return;
                    }
                }
            }

            // give it to the furthest up activeBase that has multi values
            if (activeBases.size() > 0) {
                auto const& base = activeBases[activeBases.size()-1];
                if (base->tags.contains("multi") && base->fromString
                    && (!base->ignorePrefix || !args[i].starts_with(*base->ignorePrefix))) {
                    base->fromString(args[i]);
                    return;
                }
            }

            if (unprocessedParameters) {
                for (;i < args.size(); ++i) {
                    unprocessedParameters->push_back(args[i]);
                }
            } else {
                throw std::runtime_error{std::string{"unexpected cli argument \""} + std::string{args[i]} + "\""};
            }
        };
        try {
            handleToken();
        } catch (...) {
            // during completion, an invalid earlier token must not hide the suggestions
            if (!completion) throw;
        }
    }
    if (completion) {
        exit(0);
    }

    // arguments that received their value through an environment variable
    // (they count as given, e.g. when checking "required" arguments)
    auto setByEnv = std::unordered_set<ArgumentBase const*>{};

    auto isGivenOnCli = [&](ArgumentBase const* arg) {
        return std::ranges::find(activeBases, arg) != activeBases.end();
    };

    // apply environment variables after the command line, so that
    // - arguments given on the command line are not touched (CLI overrides env)
    // - children are only considered if their parent was given (CLI or env)
    {
        auto applyEnv = [&](ArgumentBase& arg) {
            for (auto const& env : arg.env) {
                auto ptr = std::getenv(env.c_str());
                if (!ptr) continue;
                auto value = std::string_view{ptr};
                if (isFlag(arg)) {
                    // flags take no value: an empty or true-like value sets the flag,
                    // a false-like value ("0", "false", "no") leaves it unset
                    auto isTrue = value.empty();
                    if (!isTrue) {
                        try {
                            isTrue = parseFromString<bool>(value);
                        } catch (std::exception const& e) {
                            throw std::runtime_error{"environment variable " + env + ": " + e.what()};
                        }
                    }
                    if (isTrue) {
                        arg.init();
                        setByEnv.insert(&arg);
                    }
                    continue;
                }
                arg.init();
                try {
                    arg.fromString(value);
                } catch (std::exception const& e) {
                    throw std::runtime_error{"environment variable " + env + ": " + e.what()};
                }
                setByEnv.insert(&arg);
            }
        };
        auto visitAllArguments = std::function<void(std::vector<ArgumentBase*> const&)>{};
        visitAllArguments = [&](auto const& args) {
            for (auto arg : args) {
                if (!isGivenOnCli(arg) && arg->init) {
                    applyEnv(*arg);
                }
                if (isGivenOnCli(arg) || setByEnv.contains(arg)) {
                    visitAllArguments(arg->children);
                }
            }
        };
        visitAllArguments(Register::getInstance().arguments);
    }

    // create a list of all triggers, ordered by priority
    auto triggers = std::map<size_t, std::vector<std::tuple<clice::ArgumentBase*, std::function<void()>>>>{};
    auto f = std::function<void(std::vector<clice::ArgumentBase*>)>{};
    f = [&](auto const& args) {
        for (auto arg : args) {
            if (arg->cb) {
                triggers[arg->cb_priority].emplace_back(arg, [=]() {
                    arg->cb();
                });
            }
            f(arg->children);
        }
    };
    f(clice::Register::getInstance().arguments);

    // names an argument in error messages: its id and quoted names,
    // or for a positional argument without an id its value type
    auto describe = [](ArgumentBase const* a) -> std::string {
        if (a->args.empty()) {
            return a->id.empty() ? typeToString(*a) : a->id;
        }
        auto names = "\"" + createParameterStrList(a->args) + "\"";
        return a->id.empty() ? names : a->id + " " + names;
    };

    // trigger all calls that have an "ignore-required" tag
    {
        bool only_ignore = true;
        ArgumentBase const* blocker = nullptr;
        for (auto const& [level, cbs] : triggers) {
            for (auto const& [arg, cb] : cbs) {
                if (!only_ignore && arg->tags.contains("ignore-required")) {
                    throw std::runtime_error{"option " + describe(arg) + " could not run, since option " + describe(blocker) + " runs before it and does not have the \"ignore-required\" tag"};
                }
                if (!arg->tags.contains("ignore-required")) {
                    // do not execute any further callback
                    if (only_ignore) blocker = arg;
                    only_ignore = false;
                }
                if (only_ignore) {
                    cb();
                }
            }
        }
    }

    // an argument counts as given if it was given on the command line or via environment variable
    auto isGiven = [&](ArgumentBase const* arg) {
        return isGivenOnCli(arg) || setByEnv.contains(arg);
    };

    // check if all active arguments got parameters
    for (size_t j{0}; j < activeBases.size(); ++j) {
        auto const& base = activeBases[activeBases.size()-j-1];
        if (!base->tags.contains("multi") && base->fromString) {
            auto param = createParameterStrList(base->args);
            auto idPart = base->id.empty() ? std::string{} : "\"" + base->id + "\" ";
            throw std::runtime_error{"option " + idPart + "\"" + param + "\" is missing a value"};
        }
        for (auto child : base->children) {
            if (child->tags.contains("required")) {
                if (!isGiven(child)) {
                    throw std::runtime_error{"option " + describe(child) + " is required (enforced by " + describe(base) + ")"};
                }
            }
        }
    }

    // check if all top-level arguments got parameters
    for (auto base : Register::getInstance().arguments) {
        if (base->tags.contains("required")) {
            if (!isGiven(base)) {
                throw std::runtime_error{"option " + describe(base) + " is a required parameter"};
            }
        }
    }


    // call triggers in priority level order
    for (auto const& [level, cbs] : triggers) {
        for (auto const& [arg, cb] : cbs) {
            if (!arg->tags.contains("ignore-required")) {
                cb();
            }
        }
    }
}

struct Parse {
    std::tuple<int, char const* const*> args;
    std::string desc{};          // description of the tool
    bool allowDashCombi{false};  // allows combining "-a -b" into "-ab"
    bool helpOpt{false};         // automatically registers a --help option
    bool catchExceptions{false}; // catches exceptions and prints them
    std::function<void()> run{}; // function to run
    std::vector<std::string_view>* unprocessedParameters{};
};
inline void parse(int argc, char const* const* argv, bool allowDashCombi, std::vector<std::string_view>* unprocessedParameters) {
    auto args = std::vector<std::string_view>{};
    for (int i{0}; i < argc; ++i) {
        args.emplace_back(argv[i]);
    }
    parse(args, allowDashCombi, unprocessedParameters);
}


inline void parse(Parse const& parse) {
    auto f = [&]() {
        auto [argc, argv] = parse.args;
        clice::parse(argc, argv, parse.allowDashCombi, parse.unprocessedParameters);

        if (parse.run) {
            parse.run();
        }
    };

    auto wrappedWithHelp = [&](auto cb) {
        // only register the help names the program does not already use itself
        auto helpNames = ListOfStrings{};
        for (auto name : {"-h", "--help"}) {
            auto taken = std::ranges::any_of(Register::getInstance().arguments, [&](ArgumentBase const* a) {
                return std::ranges::find(a->args, name) != a->args.end();
            });
            if (!taken) {
                helpNames.push_back(name);
            }
        }
        if (helpNames.empty()) {
            cb();
            return;
        }
        auto cliHelp    = clice::Argument{ .args   = helpNames,
                                           .desc   = "prints the help page",
                                           .cb     = [&](){
                                                if (parse.desc.size()) {
                                                    std::cout << parse.desc << "\n\n";
                                                }
                                                std::cout << generateHelp(); exit(0);
                                            },
                                           .cb_priority = 5,
                                           .tags   = {"ignore-required"},
        };
        cb();

    };

    if (parse.catchExceptions) {
        try {
            if (parse.helpOpt) {
                wrappedWithHelp(f);
            } else {
                f();
            }
        } catch(std::exception const& e) {
            std::cerr << "error: " << e.what() << "\n";
            std::exit(1);
        } catch(...) {
            std::cerr << "unknown exception was thrown\n";
            std::exit(1);
        }
    } else {
        if (parse.helpOpt) {
            wrappedWithHelp(f);
        } else {
            f();
        }
    }
}
}
