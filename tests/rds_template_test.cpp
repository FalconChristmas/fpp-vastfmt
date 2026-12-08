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
static std::string line(const std::string &t, const RDSFields &f) { return stationTextAsLine(t, f); }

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

    // An empty RDS text falls back to the station text as one line.
    expect("line: hand-spaced screens", line("Happy   Holidays", none), "Happy Holidays");
    expect("line: words run across a break are not split", line("Happy   HolidaysFrom OurStreet", none), "Happy HolidaysFrom OurStreet");
    expect("line: a double space is not a screen break", line("Lights  On Elm St", none), "Lights On Elm St");
    expect("line: a double space is not a screen break, 2", line("Joy To  The World", none), "Joy To The World");
    expect("line: a hyphen at a break, filling the screen", line("Merry   Christm-as", none), "Merry Christmas");
    expect("line: a free-standing dash at a break stays", line("WXYZ  - Lights", none), "WXYZ - Lights");
    expect("line: a hyphen inside a word stays", line("Merry   Jay-Z Show", none), "Merry Jay-Z Show");
    expect("line: hand-spaced, blank-padded tail", line("Light   Show    88.1 FM", none), "Light Show 88.1 FM");
    expect("line: the shipped default, a word split with a hyphen", line("Merry   Christ- mas", none), "Merry Christmas");
    expect("line: plain text is not split", line("Merry Christmas Everyone", none), "Merry Christmas Everyone");
    expect("line: plain text, runs of spaces and ends", line("WXYZ  FM  Rocks ", none), "WXYZ FM Rocks");
    expect("line: one screen, trimmed", line("Lights  ", none), "Lights");
    expect("line: blank", line("        ", none), "");
    expect("line: empty", line("", none), "");
    expect("line: | is a space, a long word stays whole", line("Merry|Christmas", none), "Merry Christmas");
    expect("line: | at a screen boundary is still a space", line("Happy|Holidays|From Our|Street", none), "Happy Holidays From Our Street");
    expect("line: | joins a word split with a hyphen", line("Merry|Christ-|mas", none), "Merry Christmas");
    expect("line: | after a free-standing dash keeps it", line("WXYZ -|{Title}", song), "WXYZ - Silent Night");
    expect("line: | at the ends and doubled", line("|WXYZ||FM|", none), "WXYZ FM");
    expect("line: song details", line("Holiday|[{Title}]", song), "Holiday Silent Night");
    expect("line: song details, idle", line("Holiday|[{Title}]", none), "Holiday");
    expect("line: song details are not split into screens", line("WXYZ    {Title}", song), "WXYZ Silent Night");
    expect("line: hand-hyphenated while a song plays", line("Merry   Christ- mas", song), "Merry Christmas");
    expect("line: escapes", line("\\[Live\\]  a\\|b", none), "[Live] a|b");

    // A long title is shortened before it goes into the line.
    expect("title: trailing group dropped, the rest fits",
           fitTitleToRoom("Day-O (The Banana Boat Song) (Beetlejuice/Soundtrack Version)", 46), "Day-O (The Banana Boat Song)");
    expect("title: two trailing groups dropped",
           fitTitleToRoom("Grim Grinning Ghosts (From \"The Haunted Mansion\") [Instrumental]", 40), "Grim Grinning Ghosts");
    expect("title: only as many groups as needed", fitTitleToRoom("Song (Remix) [Edit] (Live)", 12), "Song (Remix)");
    expect("title: nested group dropped whole", fitTitleToRoom("Silent Night (Live (Remix))", 20), "Silent Night");
    expect("title: fits already, left alone", fitTitleToRoom("Silent Night (Live)", 19), "Silent Night (Live)");
    expect("title: no group, cut at a word",
           fitTitleToRoom("Halloween Party - Scary Background Sounds: Castle Thunder", 33), "Halloween Party - Scary");
    expect("title: trailing dash trimmed after the cut", fitTitleToRoom("Rock & Roll - Live", 13), "Rock & Roll");
    expect("title: an unclosed group is not a group", fitTitleToRoom("Unbalanced (paren title", 12), "Unbalanced");
    expect("title: only a group, cut, not emptied", fitTitleToRoom("(Untitled)", 5), "(Unti");
    expect("title: no space fits, cut at the limit", fitTitleToRoom("Supercalifragilisticexpialidocious", 10), "Supercalif");

    // The template filled again with the shortened title keeps the RT+ positions right.
    RDSFields longSong;
    longSong.title = fitTitleToRoom("Day-O (The Banana Boat Song) (Beetlejuice/Soundtrack Version)", 46);
    longSong.artist = "Harry Belafonte";
    e = expandRDSTemplate("{Title}[ - {Artist}]", longSong, 0);
    expect("title: the artist after it is kept", e.text, "Day-O (The Banana Boat Song) - Harry Belafonte");
    expectInt("title: artist position after a shortened title", e.artistPos, 31);

    std::printf("%s\n", failures ? "FAILED" : "all passed");
    return failures ? 1 : 0;
}
