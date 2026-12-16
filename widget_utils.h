#pragma once

#include <imgui.h>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <sys/time.h>

double get_time(void);
void add_text_rotated(ImDrawList* draw_list, ImFont* font, float font_size, ImVec2 pos, ImU32 col, const char* text, float angle_rad);

enum class LedColorState {
    Off,
    Green,
    Orange,
    Red
};

inline void draw_led(ImDrawList* draw_list, ImVec2 center, float radius, LedColorState state, float pulse_amount = 0.0f)
{
    if (radius <= 0.5f) return;

    // 1. Halo lumineux externe subtil si allumé
    if (state != LedColorState::Off) {
        ImU32 glow_col = (state == LedColorState::Green)
            ? IM_COL32(45, 225, 110, static_cast<int>(45.0f + 25.0f * pulse_amount))
            : IM_COL32(240, 55, 55,  static_cast<int>(55.0f + 35.0f * pulse_amount));
        draw_list->AddCircleFilled(center, radius * 1.65f, glow_col, 20);
    }

    // 2. Bague / collerette sombre autour de la LED
    draw_list->AddCircleFilled(center, radius * 1.18f, IM_COL32(30, 32, 36, 255), 20);
    draw_list->AddCircle(center, radius * 1.18f, IM_COL32(95, 100, 108, 160), 20, 1.0f);

    // 3. Couleurs de base selon l'état
    ImU32 base_col, bright_col, dark_col;
    switch (state) {
        case LedColorState::Green:
            base_col   = IM_COL32(30, 195, 85, 255);
            bright_col = IM_COL32(140, 255, 175, 255);
            dark_col   = IM_COL32(12, 85, 35, 255);
            break;
        case LedColorState::Red:
            base_col   = IM_COL32(225, 40, 40, 255);
            bright_col = IM_COL32(255, 145, 145, 255);
            dark_col   = IM_COL32(95, 12, 12, 255);
            break;
        case LedColorState::Orange:
            base_col   = IM_COL32(255, 165, 0, 255);
            bright_col = IM_COL32(255, 210, 100, 255);
            dark_col   = IM_COL32(120, 75, 0, 255);
            break;
        case LedColorState::Off:
        default:
            base_col   = IM_COL32(55, 58, 62, 255);
            bright_col = IM_COL32(85, 88, 94, 255);
            dark_col   = IM_COL32(25, 27, 30, 255);
            break;
    }

    // 4. Corps de la LED + dégradé interne
    draw_list->AddCircleFilled(center, radius, dark_col, 20);
    draw_list->AddCircleFilled(center, radius * 0.85f, base_col, 20);

    // 5. Reflet spéculaire ("dôme") décalé en haut à gauche
    ImVec2 spec_pos(center.x - radius * 0.30f, center.y - radius * 0.30f);
    draw_list->AddCircleFilled(spec_pos, radius * 0.32f, bright_col, 14);
}
