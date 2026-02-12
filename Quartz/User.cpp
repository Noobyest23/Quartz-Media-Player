#define _CRT_SECURE_NO_WARNINGS
#include "User.h"
#include "Util.h"

std::vector<std::string> User::image_paths;
std::vector<std::string> User::formats = { "png", "jpeg", "jpg", "gif"};
char User::file_input[1024] = "";
int User::index = 0;
float User::zoom = 1.0f;
glm::vec2 User::panOffset;
ImageData* User::currentImage = nullptr;
bool User::delete_on_next_load = false;

void User::LoadIndex(int index) {
	if (index < 0 || index >= image_paths.size()) return;
	const char* filepath = image_paths[index].c_str();
	const char* ext = get_extension(filepath);

	strncpy(file_input, image_paths[index].c_str(), sizeof(file_input));
	file_input[sizeof(index) - 1] = '\0';

	if (delete_on_next_load) {
		delete User::currentImage;
		delete_on_next_load = false;
	}


	if (strcmp(ext, "gif") == 0) {
		ImageLoader::LoadGif(filepath);
	}
	else if (isVideoFile(ext)) {
		ImageLoader::LoadVideo(filepath);
	}
	else {
		ImageLoader::LoadImage(filepath);
	}

	
	User::index = index;
}
