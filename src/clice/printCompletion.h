// SPDX-FileCopyrightText: 2023 Gottlieb+Freitag <info@gottliebtfreitag.de>
// SPDX-License-Identifier: ISC
#pragma once

#include "Argument.h"

#include <fmt/format.h>

namespace clice {

// quotes a string as a single word for bash/zsh code, e.g. a program path with spaces
inline auto shellQuote(std::string_view s) -> std::string {
    auto ret = std::string{"'"};
    for (auto c : s) {
        if (c == '\'') {
            ret += "'\\''";
        } else {
            ret += c;
        }
    }
    ret += "'";
    return ret;
}

inline void printCompletion(std::string gen) {
    // gen is either the name of the shell, or the pid of the shell, which is
    // resolved through /proc (only available on linux)
    if (gen != "bash" && gen != "zsh") {
        auto path = std::filesystem::path{fmt::format("/proc/{}/exe", gen)};
        // keep gen unchanged if it is no pid (or the process can't be inspected,
        // e.g. it belongs to another user), so errors show what the user gave
        auto ec     = std::error_code{};
        auto target = read_symlink(path, ec);
        if (!ec) {
            gen = target.filename().string();
        }
    }
    if (gen == std::string{"bash"}) {
        fmt::print("{}\ncomplete -F clice_GetOpts {} {}",
R"bash(function _clice_dequote ()
{
    # Removes shell quoting ('...', "...", \x and a leading ~) from word $1 and
    # stores the result in the variable named $2. The word is never evaluated,
    # so nothing typed on the command line gets executed.
    local IN="$1" OUT="" STATE="" C I
    for (( I=0; I < ${#IN}; ++I )); do
        C="${IN:I:1}"
        if [ "${STATE}" = "'" ]; then
            if [ "${C}" = "'" ]; then
                STATE=""
            else
                OUT+="${C}"
            fi
        elif [ "${STATE}" = '"' ]; then
            if [ "${C}" = '"' ]; then
                STATE=""
            elif [ "${C}" = '\' ]; then
                case "${IN:I+1:1}" in
                    '"'|'\'|'$'|'`') (( ++I )); OUT+="${IN:I:1}" ;;
                    *) OUT+="${C}" ;;
                esac
            else
                OUT+="${C}"
            fi
        elif [ "${C}" = "'" ] || [ "${C}" = '"' ]; then
            STATE="${C}"
        elif [ "${C}" = '\' ]; then
            (( ++I ))
            OUT+="${IN:I:1}"
        else
            OUT+="${C}"
        fi
    done
    if [ "${IN:0:1}" = "~" ] && { [ "${OUT}" = "~" ] || [ "${OUT:0:2}" = "~/" ]; }; then
        OUT="${HOME}${OUT:1}"
    fi
    printf -v "$2" '%s' "${OUT}"
}

function clice_GetOpts ()
{
    WORD_TO_COMPLETE=${COMP_WORDS[COMP_CWORD]}
    if [ "${COMP_LINE:COMP_POINT-1:1}" = ' ' ]; then
        WORD_TO_COMPLETE=""
    fi

    # Collect the words up to the cursor. Words that readline split at
    # COMP_WORDBREAKS (e.g. at "=" or ":") without whitespace in between are
    # glued back together.
    local LINE="${COMP_LINE:0:COMP_POINT}"
    local -a WORDS=() ENVS=() ARGS=()
    local POS=0 I W GAP VALUE
    for (( I=0; I <= COMP_CWORD; ++I )); do
        GAP=0
        while [[ "${LINE:POS:1}" == [[:space:]] ]]; do
            (( ++POS ))
            GAP=1
        done
        W="${LINE:POS:${#COMP_WORDS[I]}}"
        (( POS += ${#W} ))
        if (( I > 0 && GAP == 0 )); then
            WORDS[-1]+="${W}"
        else
            WORDS+=("${W}")
        fi
    done

    # Dequote the words, leading variable assignments (FOO=1 tool ...) are
    # passed as environment variables
    for W in "${WORDS[@]}"; do
        _clice_dequote "${W}" VALUE
        if [ ${#ARGS[@]} -eq 0 ] && [[ "${W}" =~ ^[A-Za-z_][A-Za-z0-9_]*= ]]; then
            ENVS+=("${VALUE}")
        else
            ARGS+=("${VALUE}")
        fi
    done

    local -a HINTS
    readarray -t HINTS <<< "$(
        for W in "${ENVS[@]}"; do
            export "${W}"
        done
        CLICE_COMPLETION= "${ARGS[@]}"
    )"

    # after a hint (" -d ", " -f " or " -f .ext") the remaining lines are plain
    # completions, filtered by the prefix typed so far
    local HINT
    local -a CANDIDATES=()
    for HINT in "${HINTS[@]:1}"; do
        if [[ -n "${HINT}" && "${HINT}" == "${WORD_TO_COMPLETE}"* ]]; then
            CANDIDATES+=("${HINT}")
        fi
    done

    if [ "${HINTS[0]}" == " -d " ]; then
        compopt -o filenames
        COMPREPLY=("${CANDIDATES[@]}")
        local IFS=$'\n'
        COMPREPLY+=( $(compgen -d -- "${2}") )
    elif [ "${HINTS[0]}" == " -f " ]; then
        compopt -o filenames
        COMPREPLY=("${CANDIDATES[@]}")
        local IFS=$'\n'
        COMPREPLY+=( $(compgen -f -- "${2}") )
    elif [[ "${HINTS[0]}" =~ " -f " ]]; then
        compopt -o filenames
        local -a parts=(${HINTS[0]})
        local EXT="${parts[1]}"

        COMPREPLY=("${CANDIDATES[@]}")

        local IFS=$'\n'
        COMPREPLY+=( $(compgen -d -- "${2}") )
        COMPREPLY+=( $(compgen -f -X "!*${EXT}" -- "${2}") )

    elif [ ${#HINTS} -eq 0 ]; then
        COMPREPLY=()
    else
        # keep the hints array intact and filter it by the prefix typed so far
        COMPREPLY=()
        for HINT in "${HINTS[@]}"; do
            if [[ -n "${HINT}" && "${HINT}" == "${WORD_TO_COMPLETE}"* ]]; then
                COMPREPLY+=("${HINT}")
            fi
        done
    fi
})bash", shellQuote(argv0), shellQuote(std::filesystem::path{argv0}.filename().string()));
    } else if (gen == std::string{"zsh"}) {
        fmt::print("{}\ncompdef clice_GetOpts -P \"(|*/)$(basename {})\" -N\nunset \"_comps[$(basename {})]\"\n",
R"abc(clice_GetOpts () {
    completions=$(CLICE_COMPLETION= "${(@Q)words[@]:0:$CURRENT}")
    completions=(${(@f)completions})

    # after a hint (" -d ", " -f " or " -f .ext") the remaining lines are plain completions
    if [ "${completions[1]}" = " -d " ]; then
        _files -/
        compadd -- "${completions[@]:1}"
    elif [ "${completions[1]}" = " -f " ]; then
        _files
        compadd -- "${completions[@]:1}"
    elif [[ "${completions}" =~ " -f " ]]; then
        EXT="$(echo "${completions}" | cut -d ' ' -f 3)"
        _files -g "*${EXT}"
        # the remaining lines are plain completions
        compadd -- "${completions[@]:1}"
    else
        compadd -- "${completions[@]}"
    fi
})abc", shellQuote(argv0), shellQuote(argv0));
    } else {
        fmt::print(stderr, "unknown generator for shell '{}', set CLICE_GENERATE_COMPLETION to \"bash\", \"zsh\" or the shell's pid ($$, linux only)\n", gen);
        exit(1);
    }
}

}
