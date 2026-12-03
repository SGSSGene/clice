// SPDX-FileCopyrightText: 2023 Gottlieb+Freitag <info@gottliebtfreitag.de>
// SPDX-License-Identifier: ISC
#pragma once

#include "parseString.h"

#include <algorithm>
#include <any>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <typeindex>
#include <typeinfo>
#include <unordered_set>
#include <utility>
#include <vector>

namespace clice {

inline std::string argv0; // Parser will fill this

struct ArgumentBase {
    ArgumentBase*                           parent{};
    std::vector<std::string>                args;
    std::vector<std::string>                env;
    std::string                             id;
    std::string                             desc;
    std::optional<std::vector<std::string>> mapping{};
    std::unordered_set<std::string>         tags;
    std::optional<std::string>              ignorePrefix{}; // ignore values that start with this prefix
    std::optional<std::string>              completion{};
    std::function<std::vector<std::string>()> completion_fn;
    std::vector<ArgumentBase*>              children;  // child parameters
    bool                                    symlink{};  // a symlink, for example to "slix-env", should actually call "slix env"
    std::type_index                         type_index;

    bool isInit = false;
    std::function<void()> init;
    std::function<void(std::string_view)>       fromString;
    std::function<std::optional<std::string>()> toString;
    std::function<void()> cb;
    size_t                cb_priority{100};

    ArgumentBase() = delete;
    ArgumentBase(ArgumentBase* parent, std::type_index idx);
    virtual ~ArgumentBase();
    ArgumentBase(ArgumentBase const&) = delete;
    ArgumentBase(ArgumentBase&&) = delete;
    auto operator=(ArgumentBase const&) -> ArgumentBase& = delete;
    auto operator=(ArgumentBase&&) -> ArgumentBase& = delete;

    void validateOrThrowInvariant() const;
};

struct Register {
    std::vector<ArgumentBase*> arguments;
    std::unordered_set<ArgumentBase const*> constructed; // arguments that can accept children
    std::vector<ArgumentBase*> pending;                  // children whose parent is not constructed yet

    static auto getInstance() -> Register& {
        static Register instance;
        return instance;
    }
};

inline ArgumentBase::ArgumentBase(ArgumentBase* parent, std::type_index idx)
    : parent{parent}
    , type_index{idx}
{
    auto& reg = Register::getInstance();
    if (parent) {
        // if the parent exists, add this argument to the parent's children
        if (reg.constructed.contains(parent)) {
            parent->children.push_back(this);
        } else {
            // if the parent is not constructed yet, add this argument to the pending list
            reg.pending.push_back(this);
        }
    } else {
        reg.arguments.push_back(this);
    }

    // adopt children that were constructed before this argument
    for (auto child : reg.pending) {
        if (child->parent == this) {
            children.push_back(child);
        }
    }
    std::erase_if(reg.pending, [&](ArgumentBase* child) { return child->parent == this; });
    reg.constructed.insert(this);
    for (auto child : children) {
        child->validateOrThrowInvariant();
    }
}

inline ArgumentBase::~ArgumentBase() {
    auto& reg = Register::getInstance();
    if (parent) {
        if (reg.constructed.contains(parent)) {
            auto& children = parent->children;
            children.erase(std::remove(children.begin(), children.end(), this), children.end());
        }
    } else {
        auto& children = reg.arguments;
        children.erase(std::remove(children.begin(), children.end(), this), children.end());
    }
    std::erase(reg.pending, this);
    reg.constructed.erase(this);
    for (auto child : children) {
        child->parent = nullptr;
    }
}

inline void ArgumentBase::validateOrThrowInvariant() const {
    // a child whose parent is not constructed yet is checked once the parent adopts it
    if (parent && !Register::getInstance().constructed.contains(parent)) {
        return;
    }
    auto const& self = *this;
    auto checkAgainstOther = [&](ArgumentBase const* child) {
        if (&self == child) return;
        for (auto const& s : args) {
            for (auto const& s2 : child->args) {
                if (s == s2) {
                    throw std::runtime_error{"two options register the same option/flag \"" + s + "\""};
                }
            }
        }
    };
    if (parent) {
        for (auto const& child : parent->children) {
            checkAgainstOther(child);
        }
    } else {
        for (auto const& child : Register::getInstance().arguments) {
            checkAgainstOther(child);
        }
    }
}

struct ListOfStrings : std::vector<std::string> {
    ListOfStrings() {}
    ListOfStrings(char const* str) {
        emplace_back(str);
    }
    ListOfStrings(std::string str) {
        emplace_back(str);
    }
    ListOfStrings(std::initializer_list<std::string> list) {
        for (auto& l : list) {
            emplace_back(std::move(l));
        }
    }
    ListOfStrings(std::initializer_list<char const*> list) {
        for (auto l : list) {
            emplace_back(l);
        }
    }
};

template <typename S>
constexpr bool HasPushBack = requires {
    typename S::value_type;
    { std::declval<S>().push_back(std::declval<typename S::value_type>()) };
};

// value of a mapping key, nullptr if the key is not part of the mapping
template <typename T>
auto findMapping(std::vector<std::pair<std::string, T>> const& mapping, std::string_view key) -> T const* {
    for (auto const& [k, v] : mapping) {
        if (k == key) return &v;
    }
    return nullptr;
}

template <typename T = std::nullptr_t, typename CBType = std::function<void()>, typename ...TParents>
struct Argument {
    Argument<TParents...>*     parent{};
    ListOfStrings              args{};
    ListOfStrings              env{};
    std::string                id{}; // some identification, like <threadNbr>
    bool                       symlink{};
    std::string                desc{};
    bool                       isSet{};   // (not for the user)
    T                          value{};
    std::optional<std::string> ignorePrefix{}; // ignore values that start with this prefix
    std::optional<std::string> suffix{};  // require a suffix like "b" (bytes) or "s" (seconds)
    mutable std::any           anyType{}; // used if T is a callback (not for the user)
    std::function<std::vector<std::string>()> completion{};
    CBType                                            cb{[]{}};
    size_t                                            cb_priority{100}; // lower priorities are triggered before higher ones
    // keys in declaration order; type_identity_t keeps T out of class template argument
    // deduction, so .mapping = std::nullopt works and T is deduced from .value
    std::optional<std::vector<std::pair<std::string, std::type_identity_t<T>>>> mapping{};
    std::unordered_set<std::string>                   tags{};  // known tags: "required", "ignore-required", "short: <name>" (see README)

    operator bool() const {
        return isSet;
    }

    auto operator*() const -> auto const&
        requires (!std::same_as<T, std::nullptr_t>)
    {
        if constexpr (std::is_invocable_v<T>) {
            using R = std::decay_t<decltype(value())>;
            if (!anyType.has_value()) {
                anyType = value();
            }
            return *std::any_cast<R>(&anyType);
        } else {
            return value;
        }
    }

    auto operator->() const -> auto const* {
        auto const& r = **this;
        return &r;
    }

    struct CTor {
        ArgumentBase arg;
        static auto detectType() -> std::type_index {
            if constexpr (std::is_invocable_v<T>) {
                // Get the type_index of a lambda
                return std::type_index(typeid(std::invoke_result_t<T>));
            }
            return std::type_index(typeid(T));
        };
        CTor(Argument& desc)
            : arg { desc.parent?&desc.parent->storage.arg:nullptr, detectType()}
        {
            arg.args         = desc.args;
            arg.env          = desc.env;
            arg.id           = desc.id;
            arg.symlink      = desc.symlink;
            arg.desc         = desc.desc;
            arg.ignorePrefix = desc.ignorePrefix;
            arg.validateOrThrowInvariant();

            if (desc.completion) {
                arg.completion_fn = desc.completion;
            } else {
                if constexpr (std::same_as<std::filesystem::path, T>) {
                    arg.completion = " -f ";
                } else if (desc.mapping) {
                    std::string str;
                    for (auto [key, value] : *desc.mapping) {
                        str += key + "\n";
                    }
                    arg.completion = str;
                } else {
                    // lists complete like their elements
                    if constexpr (HasPushBack<T>) {
                        if constexpr (std::same_as<typename T::value_type, std::filesystem::path>) {
                            arg.completion = " -f ";
                        } else if constexpr (std::same_as<typename T::value_type, bool>) {
                            arg.completion = "false\ntrue\n";
                        }
                    }
                }
            }
            if (desc.mapping) {
                auto v = std::vector<std::string>{};
                for (auto const& [key, value] : *desc.mapping) {
                    v.push_back(key);
                }
                arg.mapping = v;
            }
            arg.tags = desc.tags;

            bool isMulti = HasPushBack<T> && !std::same_as<std::string, T> && !std::same_as<std::filesystem::path, T>;
            if (isMulti) {
                arg.tags.insert("multi");
            }
            arg.init = [&]() {
                desc.isSet = true;
                if constexpr (requires() {
                    { desc.cb() };
                }) {
                    arg.cb = [&]() {
                        if (arg.isInit) return;
                        desc.cb();
                        arg.isInit = true;
                    };
                } else if constexpr (requires() {
                    { desc.cb(*desc) };
                }) {
                    arg.cb = [&]() {
                        if (arg.isInit) return;
                        desc.cb(*desc);
                        arg.isInit = true;
                    };
                } else {
                    []<bool cb_signature_valid = false> {
                        static_assert(cb_signature_valid, "clice::Argument: .cb must be callable as cb() or as cb(value) (for arguments with a .value)");
                    }();
                }
                arg.cb_priority = desc.cb_priority;
                if constexpr (std::same_as<std::nullptr_t, T>) {
                } else if constexpr (std::is_arithmetic_v<T>) {
                    arg.fromString = [&](std::string_view s) {
                        if (desc.mapping) {
                            if (!findMapping(*desc.mapping, s)) {
                                std::string validValues{};
                                for (auto [key, value] : *desc.mapping) {
                                    validValues += key + ", ";
                                }
                                if (validValues.size() > 2) {
                                    validValues.pop_back();
                                    validValues.pop_back();
                                }
                                throw std::runtime_error{"invalid value \"" + std::string{s} + "\". Valid values are: [ " + validValues + " ]"};
                            }
                            desc.value = *findMapping(*desc.mapping, s);
                        } else {
                            if (desc.suffix) {
                                if (!s.ends_with(desc.suffix.value())) {
                                    throw std::runtime_error{"expected the suffix \"" + desc.suffix.value() + "\""};
                                }
                                auto t = s.substr(0, s.size() - desc.suffix->size());
                                desc.value = parseFromString<T>(t);
                            } else {
                                desc.value = parseFromString<T>(s);
                            }
                        }
                        arg.fromString = nullptr;
                    };
                } else if constexpr (   std::same_as<std::string, T>
                                     || std::same_as<std::filesystem::path, T>
                                     || std::is_enum_v<T>) {
                    arg.fromString = [&](std::string_view s) {
                        if (desc.mapping) {
                            if (!findMapping(*desc.mapping, s)) {
                                std::string validValues{};
                                for (auto [key, value] : *desc.mapping) {
                                    validValues += key + ", ";
                                }
                                if (validValues.size() > 2) {
                                    validValues.pop_back();
                                    validValues.pop_back();
                                }
                                throw std::runtime_error{"invalid value \"" + std::string{s} + "\". Valid values are: [ " + validValues + " ]"};
                            }

                            desc.value = *findMapping(*desc.mapping, s);
                        } else {
                            desc.value = parseFromString<T>(s);
                        }
                        arg.fromString = nullptr;
                    };
                } else if constexpr (HasPushBack<T>) {
                    arg.fromString = [&](std::string_view s) {
                        if (desc.mapping) {
                            throw std::runtime_error("Type can't use mapping");
                        } else {
                            using value_type = typename T::value_type;
                            if constexpr (std::integral<value_type> || std::floating_point<value_type>) {
                                if (desc.suffix) {
                                    if (!s.ends_with(desc.suffix.value())) {
                                        throw std::runtime_error{"expected the suffix \"" + desc.suffix.value() + "\""};
                                    }
                                    auto t = s.substr(0, s.size() - desc.suffix->size());
                                    desc.value.push_back(parseFromString<value_type>(t));
                                } else {
                                    desc.value.push_back(parseFromString<value_type>(s));
                                }
                            } else {
                                desc.value.push_back(parseFromString<value_type>(s));
                            }
                        }
                    };
                } else if constexpr (std::is_invocable_v<T>) {
                    arg.fromString = [&](std::string_view s) {
                        using RT = std::invoke_result_t<T>;
                        desc.anyType = parseFromString<RT>(s);
                        arg.fromString = nullptr;
                    };
                } else {
                    []<bool type_available = false> {
                        static_assert(type_available, "Type can't be used as a value type in clice::Argument");
                    }();
                }
            };
            arg.toString = [&]() -> std::optional<std::string> {
                auto reverseMapping = [&](auto v) -> std::string {
                    for (auto const& [key, value] : *desc.mapping) {
                        if (value == v) return key;
                    }
                    return "unknown";
                };

                if constexpr (std::same_as<std::nullptr_t, T>) {
                    return std::nullopt;
                } else if constexpr (std::same_as<bool, T>) {
                    if (desc.mapping) return reverseMapping(desc.value);
                    return desc.value?"true":"false";
                } else if constexpr (std::same_as<char, T>) {
                    if (desc.mapping) return reverseMapping(desc.value);
                    return std::string(1, desc.value);
                } else if constexpr (std::floating_point<T>) {
                    if (desc.mapping) return reverseMapping(desc.value);
                    // shortest representation that reads back as the same value (to_string would always use 6 decimals)
                    char buf[64];
                    auto res = std::to_chars(buf, buf + sizeof(buf), desc.value);
                    return std::string{buf, res.ptr};
                } else if constexpr (std::is_arithmetic_v<T>) {
                    if (desc.mapping) return reverseMapping(desc.value);
                    return std::to_string(desc.value);
                } else if constexpr (std::same_as<std::string, T>) {
                    if (desc.mapping) return reverseMapping(desc.value);
                    if (desc.value.empty()) return "\"\"";
                    return desc.value;
                } else if constexpr (std::same_as<std::filesystem::path, T>) {
                    if (desc.mapping) return reverseMapping(desc.value);
                    if (desc.value.string() == "") return "\"\"";
                    return desc.value.string();
                } else if constexpr (std::is_enum_v<T>) {
                    if (desc.mapping) return reverseMapping(desc.value);
                    using UT = std::underlying_type_t<T>;
                    return std::to_string(static_cast<UT>(desc.value));
                } else if constexpr (HasPushBack<T>) {
                    return std::nullopt;
                } else if constexpr (std::is_invocable_v<T>) {
                    return std::nullopt;
                } else {
                    []<bool type_available = false> {
                        static_assert(type_available, "Type can't be used as a value type in clice::Argument");
                    }();
                }
            };

        }
    } storage{*this};
};

}
