#pragma once

// Expands the station-text and RDS-text templates. Header-only and free of FPP so the tests can
// run it anywhere.
//
// Works on RDS bytes - template and fields already through utf8ToRDS() - so every position and
// pad below counts on-air characters. The syntax characters ([ ] { } | \) are plain ASCII and
// map to themselves in the RDS character set.
//
//   {Title} {Artist} {Album} {Genre} {Track} {Length}   the current song's details
//   [ ... ]   left out when none of the fields inside it has a value, so "[{Artist} - ]{Title}"
//             drops the dash for a song with no artist. A group with no fields in it is left
//             out when nothing is playing.
//   |         pads with spaces to the next screen boundary (station text: 8 characters), so a
//             word can be kept off a screen break. Literal where there are no screens (RDS text).
//   \x        the character x itself, for a literal [ ] { } | or \.
//
// An unknown {Name} is copied through as written.

#include <cstdio>
#include <cstring>
#include <string>

struct RDSFields {
    std::string title;
    std::string artist;
    std::string album;
    std::string genre;
    std::string track;    // "" when unknown
    std::string length;   // "m:ss", "" when unknown

    bool empty() const {
        return title.empty() && artist.empty() && album.empty() && genre.empty() &&
               track.empty() && length.empty();
    }
    static std::string formatLength(int seconds) {
        if (seconds <= 0) {
            return "";
        }
        char buf[32];
        snprintf(buf, sizeof(buf), "%d:%02d", seconds / 60, seconds % 60);
        return buf;
    }
};

struct RDSExpanded {
    std::string text;
    int artistPos = -1;   // where {Artist} / {Title} first landed in text, for RT+; -1 if absent
    int titlePos = -1;
};

// screen: the screen width "|" pads to, 0 where "|" is literal, or -1 to mark it with a newline
// (which neither a template nor a field can hold: utf8ToRDS() makes control characters spaces).
inline RDSExpanded expandRDSTemplate(const std::string &tmpl, const RDSFields &f, int screen) {
    struct Field {
        const char *name;
        const std::string *value;
    };
    const Field fields[] = {
        {"{Title}", &f.title}, {"{Artist}", &f.artist}, {"{Album}", &f.album},
        {"{Genre}", &f.genre}, {"{Track}", &f.track},   {"{Length}", &f.length},
    };

    RDSExpanded out;
    std::string &o = out.text;

    // Inside a [ ] group: where it began in the output, the RT+ positions as they were before
    // it, and whether any field in it has had a value yet.
    bool inGroup = false;
    size_t groupStart = 0;
    int groupArtist = -1, groupTitle = -1;
    bool groupHasField = false, groupHasValue = false;

    for (size_t x = 0; x < tmpl.size(); x++) {
        char c = tmpl[x];
        if (c == '\\' && x + 1 < tmpl.size()) {
            o += tmpl[++x];
        } else if (c == '[' && !inGroup) {
            inGroup = true;
            groupStart = o.size();
            groupArtist = out.artistPos;
            groupTitle = out.titlePos;
            groupHasField = groupHasValue = false;
        } else if (c == ']' && inGroup) {
            inGroup = false;
            bool keep = groupHasField ? groupHasValue : !f.empty();
            if (!keep) {
                o.resize(groupStart);
                out.artistPos = groupArtist;
                out.titlePos = groupTitle;
            }
        } else if (c == '|' && screen > 0) {
            size_t rem = o.size() % screen;
            if (rem) {
                o.append(screen - rem, ' ');
            }
        } else if (c == '|' && screen < 0) {
            o += '\n';
        } else if (c == '{') {
            const Field *match = nullptr;
            for (const auto &fd : fields) {
                if (tmpl.compare(x, strlen(fd.name), fd.name) == 0) {
                    match = &fd;
                    break;
                }
            }
            if (!match) {
                o += c;
                continue;
            }
            if (match->value == &f.artist && out.artistPos < 0) {
                out.artistPos = (int)o.size();
            } else if (match->value == &f.title && out.titlePos < 0) {
                out.titlePos = (int)o.size();
            }
            o += *match->value;
            groupHasField = true;
            groupHasValue |= !match->value->empty();
            x += strlen(match->name) - 1;
        } else {
            o += c;
        }
    }
    // An unclosed [ is closed at the end, so a typo hides at most the tail rather than
    // putting a stray bracket on air.
    if (inGroup) {
        bool keep = groupHasField ? groupHasValue : !f.empty();
        if (!keep) {
            o.resize(groupStart);
            out.artistPos = groupArtist;
            out.titlePos = groupTitle;
        }
    }
    return out;
}

// The station text as one RadioText line, for when the RDS text comes out empty. "|" becomes a
// space, or joins a word split with a hyphen ("Merry|Christ-|mas" gives "Merry Christmas"), and
// runs of spaces become one.
//
// Text spaced by hand for the 8-character screens needs nothing more: its padding is runs of
// spaces. The one thing put back is a word hyphenated by hand at a screen break, as in the shipped
// "Merry   Christ- mas": with no "|" and no song details in it, a screen that ends in a hyphen
// after a letter (and any spaces), followed by a screen that starts with a letter, is joined like
// "-|". Screens are not split anywhere else; text that runs words across a screen break, like
// "HolidaysFrom", should use "|". Guessing at those once turned "Lights  On Elm St" into
// "Lights On Elm S t".
inline std::string stationTextAsLine(const std::string &tmpl, const RDSFields &f) {
    std::string text = expandRDSTemplate(tmpl, f, -1).text;
    if (text.size() > 8 && text.find('\n') == std::string::npos &&
        text == expandRDSTemplate(tmpl, RDSFields(), -1).text) {
        // From the last break back, so an insertion does not move the breaks still to check.
        for (size_t x = (text.size() - 1) / 8 * 8; x >= 8; x -= 8) {
            size_t last = text.find_last_not_of(' ', x - 1);
            if (last != std::string::npos && last > x - 8 && text[last] == '-' &&
                    text[last - 1] != ' ' && text[x] != ' ') {
                text.insert(x, 1, '\n');
            }
        }
    }

    std::string line;
    for (char c : text) {
        if (c == '\n') {
            while (!line.empty() && line.back() == ' ') {
                line.pop_back();
            }
            size_t n = line.size();
            if (n > 1 && line[n - 1] == '-' && line[n - 2] != ' ') {
                line.pop_back();
                continue;
            }
            c = ' ';
        }
        if (c != ' ' || (!line.empty() && line.back() != ' ')) {
            line += c;
        }
    }
    if (!line.empty() && line.back() == ' ') {
        line.pop_back();
    }
    return line;
}

inline void trimTrailingSeparators(std::string &s) {
    while (!s.empty() && (s.back() == ' ' || s.back() == '-')) {
        s.pop_back();
    }
}

// Removes one balanced "(...)" or "[...]" group from the end of s, with the separators before it.
// Leaves s alone, and returns false, when it does not end in a closed group or when nothing would
// be left.
inline bool dropTrailingGroup(std::string &s) {
    size_t end = s.find_last_not_of(' ');
    if (end == std::string::npos || (s[end] != ')' && s[end] != ']')) {
        return false;
    }
    const char close = s[end], open = close == ')' ? '(' : '[';
    int depth = 0;
    for (size_t i = end + 1; i-- > 0;) {
        if (s[i] == close) {
            depth++;
        } else if (s[i] == open && --depth == 0) {
            std::string rest = s.substr(0, i);
            trimTrailingSeparators(rest);
            if (rest.empty()) {
                return false;
            }
            s = rest;
            return true;
        }
    }
    return false;
}

// A title shortened to room characters, for a RadioText line that would be over 64. Whole trailing
// "(...)" or "[...]" groups go first, last one first and only as many as needed: "Grim Grinning
// Ghosts (Live) [Instrumental]" becomes "Grim Grinning Ghosts". If it is still too long it is cut
// at the last space that fits, or at room when there is none.
inline std::string fitTitleToRoom(const std::string &title, size_t room) {
    std::string t = title;
    while (t.size() > room && dropTrailingGroup(t)) {
    }
    if (t.size() <= room) {
        return t;
    }
    size_t sp = t.rfind(' ', room);
    std::string out = t.substr(0, sp != std::string::npos && sp > 0 ? sp : room);
    trimTrailingSeparators(out);
    return out.empty() ? t.substr(0, room) : out;
}
