#pragma once
// Adjustable logical pixels (96 dpi), milliseconds. See README.
constexpr int rail = 86, rowPitch = 100, glyph = 40, pane = 346;
constexpr int clockW = 348, clockH = 116, inset = 40;
// Estimated from the visible states, not frame-accurate OS timings.
constexpr float hintOffset = 3.f, railOffset = 5.f, exitOffset = 3.f;
constexpr float paneOffset = 36.f, clockOffset = 10.f;
constexpr int paneIn = 170, backgroundIn = 100;
constexpr int corner = 3, travel = 18, hintLeave = 65, leaveDelay = 95, fadeIn = 110, fadeOut = 85;
constexpr int selectedLeaveDelay = 10000;
int first(int h)
{
    return (h - 5 * rowPitch) / 2;
}
int hit(int y, int h)
{
    int d = y - first(h);
    return d < 0 || d >= 5 * rowPitch ? -1 : d / rowPitch;
}
