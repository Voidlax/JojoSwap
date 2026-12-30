#include "fake.h"
#include "settings.h"
using fake::check;
int main() {
    const Settings a = settings::parse(settings::fresh()), b;
    check(a.wrong.empty() && a.lucia == b.lucia && a.cast && b.cast && a.outfit == b.outfit && a.voice == b.voice && a.sound == b.sound && a.remarks == b.remarks && a.subtitles == b.subtitles && a.colour == b.colour, "the file it writes is what it does without one");
    const Settings c = settings::parse("lucia = off # no\nlucia_outfit=99\nvoice = barks\nsound = 12.5\nsubtitles = off\n");
    check(!c.lucia && c.outfit == 12 && c.voice == Settings::Barks && c.sound == 12.5f && !c.subtitles && c.wrong.empty(), "takes them over");
    const Settings d = settings::parse("lucia = maybe\nlucia_outfit = x\nvoices = on\n");
    check(d.lucia && d.outfit == 1 && d.wrong.size() > 20, "says what it didn't get");
    check(settings::parse("voice = full\nremarks = 0\n").voice == Settings::On && settings::parse("remarks = 0").remarks == 0, "an ini from before");
    check(settings::parse("name_colour = 00ff80").colour == 0x00FF80 && !settings::parse("name_colour = pink").wrong.empty(), "a colour of his own");
    check(!settings::parse("cast = off").cast && !settings::parse("cal = off").cast && settings::parse("cast = off").wrong.empty(), "the others");
    check(!settings::parse("to_be_continued = off").ending && b.ending && a.ending && settings::parse("to_be_continued = off").wrong.empty(), "the arrow");
    printf("%d failed\n", fake::bad);
    return fake::bad != 0;
}
