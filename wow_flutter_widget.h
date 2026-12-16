#pragma once

#include "widget_utils.h"

// Gemini AI generated meter

// Enum pour les calibres du Nakamichi T-100 (0.1%, 0.5%, 1.0%)
enum class Wow_flutter_range {
    Range_0_1 = 0, // Pleine échelle 0.1% (lit l'échelle 1.0 en divisant par 10)
    Range_0_5 = 1, // Pleine échelle 0.5% (échelle intérieure)
    Range_1_0 = 2  // Pleine échelle 1.0% (échelle extérieure)
};

void draw_wow_flutter_meter(
    const char* label,
    float wf_percent,
    Wow_flutter_range range = Wow_flutter_range::Range_0_5,
    ImVec2 size = ImVec2(420.0f, 220.0f)
)
{
    ImGui::BeginGroup();

    ImVec2 p_min = ImGui::GetCursorScreenPos();
    ImVec2 p_max = ImVec2(p_min.x + size.x, p_min.y + size.y);

    // Réserve l'espace dans le layout ImGui
    ImGui::Dummy(size);

    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImFont* font = ImGui::GetFont();
    float scale = size.x / 420.0f;

    // Palette identique au SpeedDeviationMeter
    const ImU32 col_bezel_outer = IM_COL32(45, 48, 52, 255);
    const ImU32 col_bezel_inner = IM_COL32(25, 25, 25, 255);
    const ImU32 col_face_bg     = IM_COL32(226, 221, 207, 255);
    const ImU32 col_face_shadow = IM_COL32(185, 180, 168, 255);
    const ImU32 col_ink         = IM_COL32(28, 30, 32, 255);
    const ImU32 col_needle      = IM_COL32(15, 15, 18, 255);
    const ImU32 col_needle_shd  = IM_COL32(15, 15, 18, 55);
    const ImU32 col_screw       = IM_COL32(95, 98, 102, 255);
    const ImU32 col_lcd_bg      = IM_COL32(42, 46, 52, 255);
    const ImU32 col_lcd_text    = IM_COL32(215, 222, 228, 255);

    // 1. Cadre externe et fond beige/crème
    float border = 6.0f * scale;
    draw_list->AddRectFilled(p_min, p_max, col_bezel_outer, 4.0f * scale);

    ImVec2 face_min(p_min.x + border, p_min.y + border);
    ImVec2 face_max(p_max.x - border, p_max.y - border);
    draw_list->AddRectFilled(face_min, face_max, col_face_bg, 2.0f * scale);

    // Ombre supérieure interne
    draw_list->AddRectFilledMultiColor(
        face_min,
        ImVec2(face_max.x, face_min.y + 14.0f * scale),
        col_face_shadow, col_face_shadow,
        IM_COL32(226, 221, 207, 0), IM_COL32(226, 221, 207, 0)
    );
    draw_list->AddRect(face_min, face_max, col_bezel_inner, 2.0f * scale, 0, 2.0f * scale);

    draw_list->PushClipRect(face_min, face_max, true);

    LedColorState state = LedColorState::Red;
    if (wf_percent < 0.08f) {
        state = LedColorState::Green;
    } else if (wf_percent < 0.25f) {
        state = LedColorState::Orange;
    }
    draw_led(draw_list, ImVec2(face_max.x - 30.0f * scale, face_min.y + 30.0f * scale), 8.0f * scale, state, 0.5f);

    // 2. Géométrie des deux arcs concentriques
    ImVec2 pivot(face_min.x + (face_max.x - face_min.x) * 0.5f, face_max.y + 8.0f * scale);
    float outer_arc_radius = (face_max.y - face_min.y) * 0.74f;
    float inner_arc_radius = outer_arc_radius - 6.0f * scale; // Double ligne concentrique serrée

    const float max_angle_offset = 0.78f; // ~44.7° de chaque côté
    const float angle_center = -IM_PI * 0.5f;
    const float angle_min = angle_center - max_angle_offset;
    const float angle_max = angle_center + max_angle_offset;

    // Tracé des deux arcs principaux
    draw_list->PathArcTo(pivot, outer_arc_radius, angle_min, angle_max, 64);
    draw_list->PathStroke(col_ink, 0, 1.5f * scale);

    draw_list->PathArcTo(pivot, inner_arc_radius, angle_min, angle_max, 64);
    draw_list->PathStroke(col_ink, 0, 1.5f * scale);

    // 3. Graduations de l'échelle EXTÉRIEURE (0.0 à 1.0, 50 subdivisions de 0.02)
    for (int i = 0; i <= 50; ++i) {
        float t = static_cast<float>(i) / 50.0f; // 0.0 -> 1.0
        float angle = angle_min + t * (angle_max - angle_min);
        float cos_a = std::cos(angle);
        float sin_a = std::sin(angle);

        bool is_major = (i % 10 == 0); // 0.0, 0.2, 0.4, 0.6, 0.8, 1.0
        bool is_mid   = (i % 5 == 0) && !is_major; // 0.1, 0.3, 0.5, 0.7, 0.9

        float tick_len   = is_major ? (12.0f * scale) : (is_mid ? (9.0f * scale) : (5.5f * scale));
        float tick_thick = is_major ? (1.8f * scale)  : (1.1f * scale);

        ImVec2 p_start(pivot.x + cos_a * outer_arc_radius, pivot.y + sin_a * outer_arc_radius);
        ImVec2 p_end(pivot.x + cos_a * (outer_arc_radius + tick_len), pivot.y + sin_a * (outer_arc_radius + tick_len));
        draw_list->AddLine(p_start, p_end, col_ink, tick_thick);

        if (is_major) {
            float val = i * 0.02f;
            char num_buf[16];
            std::snprintf(num_buf, sizeof(num_buf), "%.1f", val);

            float text_radius = outer_arc_radius + tick_len + 11.5f * scale;
            ImVec2 text_pos(pivot.x + cos_a * text_radius, pivot.y + sin_a * text_radius);
            add_text_rotated(draw_list, font, 13.5f * scale, text_pos, col_ink, num_buf, angle + IM_PI * 0.5f);
        }
    }

    // 4. Graduations de l'échelle INTÉRIEURE (0.0 à 0.5, 50 subdivisions de 0.01)
    for (int i = 0; i <= 50; ++i) {
        float t = static_cast<float>(i) / 50.0f; // 0.0 -> 1.0
        float angle = angle_min + t * (angle_max - angle_min);
        float cos_a = std::cos(angle);
        float sin_a = std::sin(angle);

        bool is_major = (i % 10 == 0); // 0.0, 0.1, 0.2, 0.3, 0.4, 0.5
        bool is_mid   = (i % 5 == 0) && !is_major; // 0.05, 0.15, 0.25, 0.35, 0.45

        float tick_len   = is_major ? (11.0f * scale) : (is_mid ? (8.0f * scale) : (5.0f * scale));
        float tick_thick = is_major ? (1.8f * scale)  : (1.1f * scale);

        ImVec2 p_start(pivot.x + cos_a * inner_arc_radius, pivot.y + sin_a * inner_arc_radius);
        ImVec2 p_end(pivot.x + cos_a * (inner_arc_radius - tick_len), pivot.y + sin_a * (inner_arc_radius - tick_len));
        draw_list->AddLine(p_start, p_end, col_ink, tick_thick);

        if (is_major) {
            float val = i * 0.01f;
            char num_buf[16];
            std::snprintf(num_buf, sizeof(num_buf), "%.1f", val);

            float text_radius = inner_arc_radius - tick_len - 11.0f * scale;
            ImVec2 text_pos(pivot.x + cos_a * text_radius, pivot.y + sin_a * text_radius);
            add_text_rotated(draw_list, font, 13.0f * scale, text_pos, col_ink, num_buf, angle + IM_PI * 0.5f);
        }
    }

    // 5. Titre central "WOW AND FLUTTER (%)"
    const char* title = "WOW AND FLUTTER (%)";
    float title_font_size = 13.0f * scale;
    ImVec2 title_size = font->CalcTextSizeA(title_font_size, FLT_MAX, 0.0f, title);
    ImVec2 title_pos(
        pivot.x - title_size.x * 0.5f,
        pivot.y - inner_arc_radius * 0.38f
    );
    draw_list->AddText(font, title_font_size, title_pos, col_ink, title);

    // 6. Deux vis / butées inférieures
    float screw_radius = 4.2f * scale;
    float screw_y = face_max.y - 12.0f * scale;
    draw_list->AddCircleFilled(ImVec2(pivot.x - 85.0f * scale, screw_y), screw_radius, col_screw, 16);
    draw_list->AddCircleFilled(ImVec2(pivot.x + 85.0f * scale, screw_y), screw_radius, col_screw, 16);

    // 7. Calcul de la position de l'aiguille selon le calibre sélectionné
    float full_scale_val = 0.5f;
    if (range == Wow_flutter_range::Range_0_1) full_scale_val = 0.1f;
    else if (range == Wow_flutter_range::Range_1_0) full_scale_val = 1.0f;

    // Normalisation [0.0 .. 1.05] avec légère butée mécanique au-delà de la pleine échelle
    float norm_val = std::clamp(wf_percent / full_scale_val, -0.03f, 1.04f);
    float needle_angle = angle_min + norm_val * (angle_max - angle_min);
    float needle_len = outer_arc_radius + 11.0f * scale;

    ImVec2 needle_tip(
        pivot.x + std::cos(needle_angle) * needle_len,
        pivot.y + std::sin(needle_angle) * needle_len
    );

    // Ombre portée de l'aiguille
    draw_list->AddLine(
        ImVec2(pivot.x + 3.0f * scale, pivot.y),
        ImVec2(needle_tip.x + 3.0f * scale, needle_tip.y + 2.0f * scale),
        col_needle_shd, 2.0f * scale
    );
    // Aiguille principale
    draw_list->AddLine(pivot, needle_tip, col_needle, 1.6f * scale);

    // 8. Cache-pivot demi-circulaire en bas
    draw_list->AddCircleFilled(ImVec2(pivot.x, face_max.y + 4.0f * scale), 28.0f * scale, col_bezel_outer, 32);

    // 9. Afficheur numérique en bas à droite ("0.120 %")
    float box_w = 66.0f * scale;
    float box_h = 20.0f * scale;
    ImVec2 box_max(face_max.x - 30.0f * scale, face_max.y - 16.0f * scale);
    ImVec2 box_min(box_max.x - box_w, box_max.y - box_h);

    draw_list->AddRectFilled(box_min, box_max, col_lcd_bg, 2.0f * scale);

    char val_buf[32];
    std::snprintf(val_buf, sizeof(val_buf), "%.3f", std::max(0.0f, wf_percent));
    float val_font_size = 15.0f * scale;
    ImVec2 val_txt_size = font->CalcTextSizeA(val_font_size, FLT_MAX, 0.0f, val_buf);

    ImVec2 val_pos(
        box_max.x - val_txt_size.x - 5.0f * scale,
        box_min.y + (box_h - val_txt_size.y) * 0.5f
    );
    draw_list->AddText(font, val_font_size, val_pos, col_lcd_text, val_buf);

    // Symbole "%" à droite de l'encadré
    ImVec2 unit_pos(box_max.x + 5.0f * scale, val_pos.y);
    draw_list->AddText(font, val_font_size, unit_pos, col_ink, "%");

    draw_list->PopClipRect();
    ImGui::EndGroup();
}