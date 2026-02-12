#pragma once
#include <string>
#include "User.h"


const char* get_extension(const char* filepath);
bool isAcceptedFormat(const char* filepath);
bool isVideoFile(const char* extension);
std::string stripQuotes(const std::string& path);
