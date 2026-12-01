// Station-text and RDS-text template expansion (src/RDSTemplate.h). Needs nothing from FPP:
//   make -C tests rds_template_test && ./tests/rds_template_test
#include "../src/RDSTemplate.h"

#include <cstdio>
#include <string>

static int failures = 0;
static void expect(const std::string &what, const std::string &got, const std::string &want) {
    bool ok = got == want;
    std::printf("%s  %s%s%s%s%s\n", ok ? "PASS" : "FAIL", what.c_str(), ok ? "" : "  got: [",
                ok ? "" : got.c_str(), ok ? "" : "] want: [", ok ? "" : (want + "]").c_str());
    if (!ok) failures++;
}
static void expectInt(const std::string &what, int got, int want) {
    expect(what, std::to_string(got), std::to_string(want));
}
static std::string rt(const std::string &t, const RDSFields &f) { return expandRDSTemplate(t, f, 0).text; }
static std::string ps(const std::string &t, const RDSFields &f) { return expandRDSTemplate(t, f, 8).text; }

int main() {
    RDSFields none;
    RDSFields song;
    song.title = "Silent Night";
    song.artist = "Choir";
    song.album = "Carols";
    song.genre = "Holiday";
    song.track = "7";
    song.length = RDSFields::formatLength(185);
    RDSFields titleOnly;
    titleOnly.title = "Jingle Bells";
    RDSFields artistOnly;
    artistOnly.artist = "Choir";

    expect("length formats as m:ss", song.length, "3:05");
    expect("zero length is unknown", RDSFields::formatLength(0), "");

    // The new default.
    expect("default, both", rt("[{Artist} - ]{Title}", song), "Choir - Silent Night");
    expect("default, no artist drops the dash", rt("[{Artist} - ]{Title}", titleOnly), "Jingle Bells");
    expect("default, nothing playing", rt("[{Artist} - ]{Title}", none), "");

    // The old default keeps its old meaning: the group goes only when nothing in it is known.
    expect("old default, both", rt("[{Artist} - {Title}]", song), "Choir - Silent Night");
    expect("old default, title only", rt("[{Artist} - {Title}]", titleOnly), " - Jingle Bells");
    expect("old default, artist only", rt("[{Artist} - {Title}]", artistOnly), "Choir - ");
    expect("old default, nothing playing", rt("[{Artist} - {Title}]", none), "");

    // A group with no fields: left out when nothing plays, as the old [ ] rule did.
    expect("plain-text group while playing", rt("[Now: ]{Title}", song), "Now: Silent Night");
    expect("plain-text group while idle", rt("Hi[ - now playing]", none), "Hi");

    expect("every field", rt("{Title}/{Artist}/{Album}/{Genre}/{Track}/{Length}", song),
           "Silent Night/Choir/Carols/Holiday/7/3:05");
    expect("unknown field is literal", rt("{Year} {Title}", song), "{Year} Silent Night");
    expect("unterminated brace is literal", rt("{Tit", song), "{Tit");
    expect("optional length", rt("{Title}[ ({Length})]", titleOnly), "Jingle Bells");
    expect("optional length present", rt("{Title}[ ({Length})]", song), "Silent Night (3:05)");

    expect("escapes", rt("\\[x\\] \\{Title\\} a\\|b \\\\", song), "[x] {Title} a|b \\");
    expect("trailing backslash is literal", rt("a\\", song), "a\\");
    expect("stray ] is literal", rt("a]b", song), "a]b");
    expect("unclosed [ with value", rt("x[{Artist}", song), "xChoir");
    expect("unclosed [ without value", rt("x[{Artist}", none), "x");

    // | pads to the next 8-character screen in the station text only.
    expect("| pads to the screen", ps("Merry|Christmas", none), "Merry   Christmas");
    expect("| at a boundary adds nothing", ps("12345678|next", none), "12345678next");
    expect("| at the start adds nothing", ps("|Hi", none), "Hi");
    expect("| after a dropped group", ps("Hi|[{Title}|]Bye", none), "Hi      Bye");
    expect("| inside a kept group", ps("Hi|[{Title}|]Bye", titleOnly), "Hi      Jingle Bells    Bye");
    expect("| is literal in RDS text", rt("a|b", none), "a|b");

    // RT+ positions follow the first occurrence and survive a dropped group in front of them.
    RDSExpanded e = expandRDSTemplate("[{Artist} - ]{Title}", song, 0);
    expectInt("artist position", e.artistPos, 0);
    expectInt("title position", e.titlePos, 8);
    e = expandRDSTemplate("[{Artist} - ]{Title}", titleOnly, 0);
    expectInt("dropped group takes the artist position with it", e.artistPos, -1);
    expectInt("title position after a dropped group", e.titlePos, 0);
    e = expandRDSTemplate("{Title} / {Title}", song, 0);
    expectInt("first title wins", e.titlePos, 0);
    e = expandRDSTemplate("Station", song, 0);
    expectInt("no artist placeholder", e.artistPos, -1);

    std::printf("%s\n", failures ? "FAILED" : "all passed");
    return failures ? 1 : 0;
}
