#include "widget_utils.h"

double get_time(void)
{
    struct timeval tv;
    if (gettimeofday(&tv, nullptr) != 0)
        return 0.0;
    return static_cast<double>(tv.tv_sec) + static_cast<double>(tv.tv_usec) * 1e-6;
}

void add_text_rotated(ImDrawList* draw_list, ImFont* font, float font_size, ImVec2 pos, ImU32 col, const char* text, float angle_rad) {
    if (!text || !text[0]) return;
    
    const ImVec2 text_size = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, text);
    const ImVec2 center_offset(text_size.x * 0.5f, text_size.y * 0.5f);
    
    int vtx_start = draw_list->VtxBuffer.Size;
    draw_list->AddText(font, font_size, ImVec2(pos.x - center_offset.x, pos.y - center_offset.y), col, text);
    int vtx_end = draw_list->VtxBuffer.Size;

    float s = std::sin(angle_rad);
    float c = std::cos(angle_rad);

    for (int i = vtx_start; i < vtx_end; i++) {
        ImDrawVert& v = draw_list->VtxBuffer[i];
        float dx = v.pos.x - pos.x;
        float dy = v.pos.y - pos.y;
        v.pos.x = pos.x + (dx * c - dy * s);
        v.pos.y = pos.y + (dx * s + dy * c);
    }
}