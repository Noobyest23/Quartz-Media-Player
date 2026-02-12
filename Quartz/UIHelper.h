#pragma once
#include "imgui/imgui.h"

void drawArrow(ImDrawList* drawList, ImVec2 center, float size, bool pointingLeft, ImU32 color);
bool isPointInArrowArea(ImVec2 point, ImVec2 arrowCenter, float arrowSize);
void drawPlayPause(ImDrawList* drawList, ImVec2 center, float size, bool isPlaying, ImU32 color);
