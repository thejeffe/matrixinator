#pragma once
// Art deco analog clock faces for the 480x480 screen. Plain C++ (no Arduino), so the same code draws on the
// board and in tools/preview (renders PNGs of every face on a PC).
//
// Two steps: renderDial() draws the still parts (face, numerals, moon, temperatures) into a buffer once;
// drawHands() draws the hands on a copy of it every second.
#include <stdint.h>
#include <time.h>

namespace clk {

static const int W = 480, H = 480;
static const int FACE_COUNT = 19;

const char *faceName(int face);          // Gatsby, Skyline, Ivory, Midnight, Grandfather, New Year, Valentine's,
                                         // St. Patrick's, Easter, July 4th, Halloween, Thanksgiving, Christmas,
                                         // Advent, 12 Days, Digital, Nixie, Flip
const char *faceGroup(int face);         // "Classic", "Holidays" or "Digital" (for the settings page's list)
int faceAt(int i);                       // the face listed i-th in the menus (grouped; Lunar New Year with the holidays)
int holidayOf(int face);                 // which holiday a face is for (1..8, 0 = none): the countdown
// The holiday face for a date when faces switch by themselves (-1: none, keep the chosen face), with the default faces.
int holidayFaceOn(int year, int month, int mday);
// The same by holiday, so each can have its own face and length: Valentine's, St. Patrick's, Easter, July 4th,
// Halloween, Thanksgiving, Christmas, 12 Days, New Year, Advent, Lunar New Year (Tet). Each runs up to its day (Christmas and Advent to
// Christmas Eve, 12 Days to Jan 5) for its length. Overlaps: one inside another wins; otherwise the one whose day
// comes first, and the next starts the day after it.
static const int HOLIDAY_SLOTS = 11;
// How long a holiday's face shows: HL_OWN just its own days (Advent Dec 1-24, 12 Days Dec 25 - Jan 5, New Year's
// Eve and Day, the others the day itself), HL_AFTER from the day after the holiday before, HL_WEEKS + 1..3 weeks
// before the day, HL_MONTHS + 1..3 months before.
static const int HL_OWN = -1, HL_AFTER = 0, HL_WEEKS = 100, HL_MONTHS = 200;
const char *holidayName(int slot);
int holidayDefaultFace(int slot);
int holidayDefaultDays(int slot);
void setHolidayDays(int slot, int length);    // one of the HL_ values
int holidayDays(int slot);
const char *holidayLengthName(int length);    // "2 weeks before", "Just the holiday"...
int holidayOn(int year, int month, int mday);          // which holiday's days these are (-1: none)
// The coming days of each holiday (the ones going on now, or next), for the settings page: from y0-m0-d0 to y1-m1-d1.
struct HolidaySpan { int y0 = 0, m0 = 0, d0 = 0, y1 = 0, m1 = 0, d1 = 0; };
void holidaySpans(int year, int month, int mday, HolidaySpan out[HOLIDAY_SLOTS]);
bool faceHasSeconds(int face);           // false: the face never shows seconds (Advent, 12 Days)

struct Dial {
  int face = 0;
  bool moon = false;
  float moonPhase = 0;                   // 0 = new, 0.25 first quarter, 0.5 full, 0.75 last quarter
  bool temps = false;
  char in[8] = "--", out[8] = "--";      // e.g. "71", "-3" or "--"; a degree sign is added after numbers
  char inHum[8] = "", outHum[8] = "";    // e.g. "54" (a % sign is added), "--", or "" = not shown
  char pres[16] = "";                    // e.g. "983 HPA", "29.03 INHG", or "" = no pressure window
  char presWord[12] = "";                // barometer word: "STORMY", "RAIN", "CHANGE", "FAIR", "VERY DRY"
  int presTrend = 0;                     // 1 rising, -1 falling, 0 steady (an arrow after the number)
  int year = 0, month = 0, mday = 0, wday = 0;   // today (2026, 1-12, 1-31, 0 = Sunday): Advent opens doors by
                                         // it, digital shows it, the holiday faces count down to their day
  int daysToXmas = -1;                   // 0 on Christmas Day; the Christmas and Advent faces count down
};

void renderDial(uint16_t *buf, const Dial &d);    // W*H RGB565, every pixel written
// The same in two steps, so the slow part can be kept: renderBase() draws what never changes for a face
// (background, numerals; every pixel written); renderExtras() adds the windows (temperatures, moon, pressure,
// countdown) on a copy of it. baseKey() tells when a kept base no longer fits the dial.
void renderBase(uint16_t *buf, const Dial &d);
void renderExtras(uint16_t *buf, const Dial &d);
void baseKey(const Dial &d, char *out, int n);
// The time over the dial, in two layers. Faces with digits (Advent, Red LED, VFD, Nixie, Flip) draw their big
// digits in the minute layer, which is slow and only changes once a minute; everything else (hands, colon,
// seconds, AM/PM) is the second layer, drawn every tick on a copy of dial + minute layer.
bool faceHasMinuteLayer(int face);
void drawMinuteLayer(uint16_t *buf, int face, int hour24, int minute);
void drawSecondLayer(uint16_t *buf, int face, float hour, float minute, float second, bool showSeconds);
void drawHands(uint16_t *buf, int face, float hour, float minute, float second, bool showSeconds);   // both

// Whole days from the dial's date to the next day of holiday h (0 on the day; -1 without a date).
int daysToHoliday(const Dial &d, int h);

// The lit colour (0xRRGGBB) of a digital face (Digital, Nixie, Flip; 0 for the others). The glow, unlit
// segments and text follow it. Draws use it from then on (baseKey changes with it).
uint32_t digitColor(int face);
uint32_t defaultDigitColor(int face);
void setDigitColor(int face, uint32_t rgb);
// Glow around lit digits and text (0-200 %; not Flip), and how bright the unlit segments are (0-300 %; Digital).
bool digitHasGlow(int face);
bool digitHasUnlit(int face);
void setDigitLevels(int face, int glowPct, int unlitPct);
int digitGlowPct(int face);
int digitUnlitPct(int face);

// Animations drawn by the screen over the dial: the Flip face's two cards (x0, y0, x1, y1; the split is half way
// down), and the colour of the chime rings for a face (0xRRGGBB).
bool isFlip(int face);
void flipCard(int k, int &x0, int &y0, int &x1, int &y1);
uint32_t chimeColor(int face);

void init();                             // build the font once, before drawing from two tasks at a time
void setYield(void (*fn)());             // called now and then during long drawing (lets other tasks run)

float moonPhase(time_t utc);             // 0..1
const char *moonName(float phase);

}  // namespace clk
