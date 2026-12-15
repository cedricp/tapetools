#pragma once

#include <imgui.h>
#include <cmath>
#include <cstdio>
#include <algorithm>

void AddTextRotated(ImDrawList* draw_list, ImFont* font, float font_size, ImVec2 pos, ImU32 col, const char* text, float angle_rad);
