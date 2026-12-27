#pragma once
// Nocturne VX-3 layout in design units (660 x 352). The background is the validated photo (tools/vx/make_skin.py, 2x);
// the knobs turn the photo itself, the faders / switches / display / meter are drawn live on top.
namespace lay
{
constexpr float W = 660, H = 352, bgScale = 2.0f, totalH = 352;    // the photo now covers everything
// ---- photo part ----
constexpr float glassX0 = 206.0f, glassY0 = 86.0f, glassX1 = 459.0f, glassY1 = 154.0f;
constexpr float vuX0 = 497.5f, vuY0 = 96.0f, vuX1 = 570.0f, vuY1 = 141.0f;
constexpr float outX = 595.0f, outY = 120.0f, outR = 15.0f;
constexpr float progX0 = 467.5f, progY0 = 105.0f, progX1 = 490.0f, progY1 = 116.0f;
constexpr float saveX0 = 467.5f, saveY0 = 127.5f, saveX1 = 490.0f, saveY1 = 139.0f;
// ---- control panel ----
constexpr float panX0 = 30.0f, panX1 = 630.0f, panY0 = 177.0f, panY1 = 340.0f;
constexpr float compX0 = 36.0f, compX1 = 186.0f, eqX0 = 192.0f, eqX1 = 366.0f, spX0 = 372.0f, spX1 = 600.0f, mX0 = 604.0f, mX1 = 626.0f;
constexpr float secY0 = 190.0f, secY1 = 332.0f;
constexpr float row1 = 233.0f, row2 = 294.0f, kr = 14.0f;
constexpr float compX[3] = { 63.0f, 111.0f, 159.0f };
constexpr float faderX0 = 206.0f, faderDX = 19.0f, faderY0 = 222.0f, faderY1 = 310.0f;
constexpr float colorX = 345.0f, colorY = 262.0f, colorR = 14.0f;
constexpr float spX[4] = { 397.0f, 443.0f, 489.0f, 535.0f };
constexpr float modeX = 565.0f, modeY0 = 240.0f, modeY1 = 292.0f;
constexpr float pwrX = 615.0f, pwrY = 268.0f;
}
