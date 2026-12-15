#ifndef ORACLES_SHORTCUT_GAME_H
#define ORACLES_SHORTCUT_GAME_H

#include "ui_home_nav.h"
#include <wchar.h>
#include <wctype.h>

static inline int oracles_shortcut_word(const wchar_t *p, const wchar_t *end, const wchar_t *word)
{
    while (p != end && *word) {
        if (towlower(*p++) != (wint_t)*word++) return 0;
    }
    return p == end && !*word;
}

/* Only the filename identifies the game. An ambiguous shortcut must never
 * auto-load either game's state. Spaces, hyphens and '_' separate words. */
static inline OraclesHomeCommand oracles_shortcut_game(const wchar_t *path)
{
    if (!path) return ORACLES_HOME_STAY;
    const wchar_t *name = path;
    for (const wchar_t *p = path; *p; ++p)
        if (*p == L'/' || *p == L'\\') name = p + 1;
    int ages = 0, seasons = 0;
    while (*name) {
        if (!iswalnum(*name)) { ++name; continue; }
        const wchar_t *start = name;
        while (iswalnum(*name)) ++name;
        ages |= oracles_shortcut_word(start, name, L"ages") || oracles_shortcut_word(start, name, L"ooa");
        seasons |= oracles_shortcut_word(start, name, L"seasons") || oracles_shortcut_word(start, name, L"oos");
    }
    if (ages == seasons) return ORACLES_HOME_STAY;
    return ages ? ORACLES_HOME_START_AGES : ORACLES_HOME_START_SEASONS;
}

#endif
