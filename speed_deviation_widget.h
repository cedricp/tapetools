#pragma once
#include "widget_utils.h"

void draw_speed_deviation_meter(const char* label, float deviation_percent, float frequency_hz, ImVec2 size = ImVec2(420.0f, 220.0f))
{
    //deviation_percent = g_needle.update(deviation_percent);

    ImGui::BeginGroup();
    
    ImVec2 p_min = ImGui::GetCursorScreenPos();
    ImVec2 p_max = ImVec2(p_min.x + size.x, p_min.y + size.y);
    
    // Réserve l'espace dans le layout ImGui
    ImGui::Dummy(size);
    
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImFont* font = ImGui::GetFont();
    float scale = size.x / 420.0f; // Facteur d'échelle basé sur une largeur de référence de 420px

    // Palette de couleurs fidèle au Nakamichi T-100
    const ImU32 col_bezel_outer = IM_COL32(45, 48, 52, 255);
    const ImU32 col_bezel_inner = IM_COL32(25, 25, 25, 255);
    const ImU32 col_face_bg     = IM_COL32(226, 221, 207, 255); // Beige/crème vintage
    const ImU32 col_face_shadow = IM_COL32(185, 180, 168, 255); // Ombre sous le cadre haut
    const ImU32 col_ink         = IM_COL32(28, 30, 32, 255);    // Noir encre des graduations
    const ImU32 col_needle      = IM_COL32(15, 15, 18, 255);
    const ImU32 col_needle_shd  = IM_COL32(15, 15, 18, 55);
    const ImU32 col_screw       = IM_COL32(95, 98, 102, 255);
    const ImU32 col_lcd_bg      = IM_COL32(42, 46, 52, 255);
    const ImU32 col_lcd_text    = IM_COL32(215, 222, 228, 255);

    // 1. Cadre externe et fond du cadran
    float border = 6.0f * scale;
    draw_list->AddRectFilled(p_min, p_max, col_bezel_outer, 4.0f * scale);
    
    ImVec2 face_min(p_min.x + border, p_min.y + border);
    ImVec2 face_max(p_max.x - border, p_max.y - border);
    draw_list->AddRectFilled(face_min, face_max, col_face_bg, 2.0f * scale);
    
    // Légère ombre intérieure en haut du cadran pour la profondeur
    draw_list->AddRectFilledMultiColor(
        face_min, 
        ImVec2(face_max.x, face_min.y + 14.0f * scale),
        col_face_shadow, col_face_shadow, 
        IM_COL32(226, 221, 207, 0), IM_COL32(226, 221, 207, 0)
    );
    draw_list->AddRect(face_min, face_max, col_bezel_inner, 2.0f * scale, 0, 2.0f * scale);

    // Clipping strict à l'intérieur du cadran pour l'aiguille et le pivot
    draw_list->PushClipRect(face_min, face_max, true);

    LedColorState state = LedColorState::Red;
    if (fabs(deviation_percent) < 0.5f) {
        state = LedColorState::Green;
    } else if (fabs(deviation_percent) < 1.f) {
        state = LedColorState::Orange;
    }
    
    draw_led(draw_list, ImVec2(face_max.x - 30.0f * scale, face_min.y + 30.0f * scale), 8.0f * scale, state, 0.5f);

    // 2. Géométrie de l'arc et du pivot
    // Le pivot est situé tout en bas au centre du cadran
    ImVec2 pivot(face_min.x + (face_max.x - face_min.x) * 0.5f, face_max.y + 8.0f * scale);
    float arc_radius = (face_max.y - face_min.y) * 0.72f;
    
    // Angles en radians : -PI/2 correspond à la verticale (0.0%)
    // L'échelle va de -3.0% à +3.0% sur un secteur total d'environ 88 degrés
    const float max_angle_offset = 0.77f; // ~44 degrés de chaque côté
    const float angle_center = -IM_PI * 0.5f;
    const float angle_min = angle_center - max_angle_offset;
    const float angle_max = angle_center + max_angle_offset;

    // Ligne d'arc principale
    draw_list->PathArcTo(pivot, arc_radius, angle_min, angle_max, 64);
    draw_list->PathStroke(col_ink, 0, 1.8f * scale);

    // 3. Graduations (-3.0 à +3.0 par pas de 0.2)
    // On utilise des entiers (de -30 à +30 par pas de 2) pour éviter les imprécisions flottantes
    for (int step = -30; step <= 30; step += 2) {
        float val = step / 10.0f;
        float t = val / 3.0f; // Normalisé entre -1.0 et +1.0
        float angle = angle_center + t * max_angle_offset;
        
        float cos_a = std::cos(angle);
        float sin_a = std::sin(angle);

        bool is_major = (step % 10 == 0); // -3.0, -2.0, -1.0, 0.0, 1.0, 2.0, 3.0
        bool is_half  = (step % 10 == 5 || step % 10 == -5); // Non atteint avec pas de 2, mais utile si pas de 1

        float tick_len = is_major ? (12.0f * scale) : (6.5f * scale);
        float tick_thick = is_major ? (2.0f * scale) : (1.2f * scale);

        ImVec2 p_start(pivot.x + cos_a * arc_radius, pivot.y + sin_a * arc_radius);
        ImVec2 p_end(pivot.x + cos_a * (arc_radius + tick_len), pivot.y + sin_a * (arc_radius + tick_len));
        
        draw_list->AddLine(p_start, p_end, col_ink, tick_thick);

        if (is_major) {
            char num_buf[16];
            std::snprintf(num_buf, sizeof(num_buf), "%.1f", val);
            
            float text_radius = arc_radius + tick_len + 13.0f * scale;
            ImVec2 text_pos(pivot.x + cos_a * text_radius, pivot.y + sin_a * text_radius);
            
            // Inclinaison du texte tangentielle à l'arc
            float text_rot = angle + IM_PI * 0.5f;
            add_text_rotated(draw_list, font, 14.5f * scale, text_pos, col_ink, num_buf, text_rot);
        }
    }

    // 4. Texte central "SPEED DEVIATION (%)"
    const char* title = "SPEED DEVIATION (%)";
    float title_font_size = 13.5f * scale;
    ImVec2 title_size = font->CalcTextSizeA(title_font_size, FLT_MAX, 0.0f, title);
    ImVec2 title_pos(
        pivot.x - title_size.x * 0.5f,
        pivot.y - arc_radius * 0.42f
    );
    draw_list->AddText(font, title_font_size, title_pos, col_ink, title);

    // 5. Deux vis / butées inférieures
    float screw_radius = 4.2f * scale;
    float screw_y = face_max.y - 12.0f * scale;
    draw_list->AddCircleFilled(ImVec2(pivot.x - 85.0f * scale, screw_y), screw_radius, col_screw, 16);
    draw_list->AddCircleFilled(ImVec2(pivot.x + 85.0f * scale, screw_y), screw_radius, col_screw, 16);

    // 6. Aiguille (avec légère inertie visuelle / butée mécanique à +/- 3.15%)
    float clamped_dev = std::clamp(deviation_percent, -3.15f, 3.15f);
    float needle_angle = angle_center + (clamped_dev / 3.0f) * max_angle_offset;
    float needle_len = arc_radius + 10.0f * scale;
    
    ImVec2 needle_tip(
        pivot.x + std::cos(needle_angle) * needle_len,
        pivot.y + std::sin(needle_angle) * needle_len
    );

    // Ombre portée de l'aiguille sur le cadran
    draw_list->AddLine(
        ImVec2(pivot.x + 3.0f * scale, pivot.y),
        ImVec2(needle_tip.x + 3.0f * scale, needle_tip.y + 2.0f * scale),
        col_needle_shd, 2.0f * scale
    );
    // Aiguille principale
    draw_list->AddLine(pivot, needle_tip, col_needle, 1.6f * scale);

    // 7. Cache-pivot demi-circulaire en bas
    draw_list->AddCircleFilled(ImVec2(pivot.x, face_max.y + 4.0f * scale), 28.0f * scale, col_bezel_outer, 32);

    // 8. Afficheur numérique de fréquence en bas à droite ("3149.6 Hz")
    float box_w = 68.0f * scale;
    float box_h = 20.0f * scale;
    ImVec2 box_max(face_max.x - 32.0f * scale, face_max.y - 16.0f * scale);
    ImVec2 box_min(box_max.x - box_w, box_max.y - box_h);
    
    draw_list->AddRectFilled(box_min, box_max, col_lcd_bg, 2.0f * scale);
    
    char freq_buf[32];
    std::snprintf(freq_buf, sizeof(freq_buf), "%.1f", frequency_hz);
    float freq_font_size = 15.0f * scale;
    ImVec2 freq_txt_size = font->CalcTextSizeA(freq_font_size, FLT_MAX, 0.0f, freq_buf);
    
    // Alignement à droite dans l'encadré sombre
    ImVec2 freq_pos(
        box_max.x - freq_txt_size.x - 5.0f * scale,
        box_min.y + (box_h - freq_txt_size.y) * 0.5f
    );
    draw_list->AddText(font, freq_font_size, freq_pos, col_lcd_text, freq_buf);
    
    // Unité "Hz" à droite de l'encadré
    ImVec2 unit_pos(box_max.x + 5.0f * scale, freq_pos.y);
    draw_list->AddText(font, freq_font_size, unit_pos, col_ink, "Hz");

    draw_list->PopClipRect();
    ImGui::EndGroup();
}