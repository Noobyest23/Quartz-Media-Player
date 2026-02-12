#pragma once
#include "ImageLoader.h"
#include "videoplayer.h"
#include <vector>
#include <string>
#include <chrono>
#include <glm/glm.hpp>

class User {
public:
	static void LoadIndex(int index);
	static char file_input[1024];
	static std::vector<std::string> image_paths;
	static std::vector<std::string> formats;
	static int index;

	static ImageData* currentImage;

	static glm::vec2 panOffset;

	static float zoom;

	static bool delete_on_next_load;
};

