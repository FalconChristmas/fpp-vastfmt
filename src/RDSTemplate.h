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
// Text can also be spaced by hand for the 8-character screens: "Happy   HolidaysFrom OurStreet"
// shows as "Happy", "Holidays", "From Our", "Street". With no "|" and no song details in it, a
// screen other than the last that ends in two spaces is taken as that, and every screen break is
// then treated as a "|". It is a heuristic: "Joy To  The World" comes out "Joy To The Worl d".
inline std::string stationTextAsLine(const std::string &tmpl, const RDSFields &f) {
    std::string text = expandRDSTemplate(tmpl, f, -1).text;
    if (text.find('\n') == std::string::npos &&
        text == expandRDSTemplate(tmpl, RDSFields(), -1).text) {
        bool spaced = false;
        for (size_t x = 8; x < text.size(); x += 8) {
            spaced |= text[x - 1] == ' ' && text[x - 2] == ' ';
        }
        for (size_t x = 8; spaced && x < text.size(); x += 9) {
            text.insert(x, 1, '\n');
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
