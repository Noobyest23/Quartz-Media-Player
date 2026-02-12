#include "Util.h"

const char* get_extension(const char* filepath) {
	const char* dot = strrchr(filepath, '.');
	if (!dot || dot == filepath) {
		return "";
	}
	return dot + 1;
}

bool isAcceptedFormat(const char* filepath) {
	std::string ext = get_extension(filepath);

	for (const auto& format : User::formats) {
		if (format == ext) {
			return true;
		}
		if (isVideoFile(ext.c_str())) {
			return true;
		}
	}
	return false;
}

bool isVideoFile(const char* extension) {
	return std::strcmp(extension, "mp4") == 0 ||
		std::strcmp(extension, "avi") == 0 ||
		std::strcmp(extension, "mov") == 0 ||
		std::strcmp(extension, "mkv") == 0 ||
		std::strcmp(extension, "webm") == 0;
}

std::string stripQuotes(const std::string& path) {
	if (path.size() >= 2 &&
		path.front() == '"' &&
		path.back() == '"')
	{
		return path.substr(1, path.size() - 2);
	}
	return path;
}