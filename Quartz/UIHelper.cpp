#include "UIHelper.h"
#include <vector>


void drawArrow(ImDrawList* drawList, ImVec2 center, float size, bool pointingLeft, ImU32 color) {
	std::vector<ImVec2> points;

	if (pointingLeft) {
		points.push_back(ImVec2(center.x - size * 0.3f, center.y));
		points.push_back(ImVec2(center.x + size * 0.3f, center.y - size * 0.5f));
		points.push_back(ImVec2(center.x + size * 0.1f, center.y - size * 0.2f));
		points.push_back(ImVec2(center.x + size * 0.1f, center.y + size * 0.2f));
		points.push_back(ImVec2(center.x + size * 0.3f, center.y + size * 0.5f));
	}
	else {
		points.push_back(ImVec2(center.x + size * 0.3f, center.y));
		points.push_back(ImVec2(center.x - size * 0.3f, center.y - size * 0.5f));
		points.push_back(ImVec2(center.x - size * 0.1f, center.y - size * 0.2f));
		points.push_back(ImVec2(center.x - size * 0.1f, center.y + size * 0.2f));
		points.push_back(ImVec2(center.x - size * 0.3f, center.y + size * 0.5f));
	}

	drawList->AddConvexPolyFilled(points.data(), points.size(), color);
}

bool isPointInArrowArea(ImVec2 point, ImVec2 arrowCenter, float arrowSize) {
	float radius = arrowSize * 0.8f;
	float dx = point.x - arrowCenter.x;
	float dy = point.y - arrowCenter.y;
	return (dx * dx + dy * dy) <= (radius * radius);
}

void drawPlayPause(ImDrawList* drawList, ImVec2 center, float size, bool isPlaying, ImU32 color) {
	if (isPlaying) {
		float barWidth = size * 0.25f;
		float barHeight = size * 0.8f;
		float spacing = size * 0.2f;

		ImVec2 leftBar = ImVec2(center.x - spacing * 0.5f - barWidth * 0.5f, center.y - barHeight * 0.5f);
		ImVec2 rightBar = ImVec2(center.x + spacing * 0.5f - barWidth * 0.5f, center.y - barHeight * 0.5f);

		drawList->AddRectFilled(leftBar, ImVec2(leftBar.x + barWidth, leftBar.y + barHeight), color);
		drawList->AddRectFilled(rightBar, ImVec2(rightBar.x + barWidth, rightBar.y + barHeight), color);
	}
	else {
		std::vector<ImVec2> points;
		points.push_back(ImVec2(center.x - size * 0.3f, center.y - size * 0.4f));
		points.push_back(ImVec2(center.x + size * 0.3f, center.y));
		points.push_back(ImVec2(center.x - size * 0.3f, center.y + size * 0.4f));

		drawList->AddConvexPolyFilled(points.data(), points.size(), color);
	}
}