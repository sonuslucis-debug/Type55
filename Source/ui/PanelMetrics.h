#pragma once

/*
    Locked faceplate metrics, transcribed from docs/Type55-Layout-Spec.md.

    All values are design units (du) on a 1520 x 1142 canvas. The editor applies a
    single uniform scale to the whole canvas; nothing here is scaled individually.
*/

namespace PanelMetrics
{
    inline constexpr int canvasWidth  = 1520;
    inline constexpr int canvasHeight = 1142;

    inline constexpr float chassisBorder   = 26.0f;
    inline constexpr float chassisCorner   = 14.0f;
    inline constexpr float faceCorner      = 7.0f;

    inline constexpr float headerHeight    = 136.0f;
    inline constexpr float rowHeight       = 246.0f;
    inline constexpr float keybedHeight    = 216.0f;

    inline constexpr float row1Y           = headerHeight;
    inline constexpr float row2Y           = row1Y + rowHeight;
    inline constexpr float row3Y           = row2Y + rowHeight;
    inline constexpr float keybedY         = row3Y + rowHeight;

    inline constexpr float headerPadding   = 30.0f;

    inline constexpr float sectionPadX     = 9.0f;
    inline constexpr float sectionPadTop   = 14.0f;
    inline constexpr float accentRule      = 3.0f;
    inline constexpr float controlSlot     = 58.0f;
    inline constexpr float faderSlot       = 158.0f;
    inline constexpr float tierGap         = 22.0f;

    inline constexpr float knobBody        = 42.0f;
    inline constexpr float knobWrap        = 58.0f;
    inline constexpr float faderWrapW      = 38.0f;
    inline constexpr float faderCapW       = 32.0f;
    inline constexpr float faderCapH       = 17.0f;

    inline constexpr float meterWidth      = 206.0f;
    inline constexpr float meterHeight     = 88.0f;
    inline constexpr float meterGap        = 18.0f;

    // Keybed internals
    inline constexpr float keybedPadX      = 16.0f;
    inline constexpr float keybedPadY      = 22.0f;
    inline constexpr float wheelsWidth     = 104.0f;
    inline constexpr float wheelSlotW      = 32.0f;
    inline constexpr float wheelSlotH      = 144.0f;
    inline constexpr float wheelGap        = 12.0f;
    inline constexpr float wheelBodyW      = 24.0f;
    inline constexpr float wheelBodyH      = 126.0f;
    inline constexpr float keybedGap       = 16.0f;

    inline constexpr float defaultScale    = 0.80f;
    inline constexpr float minScale        = 0.65f;
    inline constexpr float maxScale        = 1.25f;
}
