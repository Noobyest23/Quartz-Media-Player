#define _CRT_SECURE_NO_WARNINGS
#include "ImageLoader.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"
#include <iostream>

ImageData ImageLoader::image;
VideoPlayer ImageLoader::vidPlayer;

void ImageLoader::LoadImage(const char* filepath) {
	DestroyImage(&image);
	unsigned char* data = stbi_load(filepath, &image.width, &image.height, &image.channels, 0);

	if (!data) {
		std::cout << "Failed to load image: " << stbi_failure_reason() << std::endl;
		return;
	}

	glGenTextures(1, &image.textureID);
	glBindTexture(GL_TEXTURE_2D, image.textureID);


	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);



	GLenum format;

	switch (image.channels) {
	case 1:
		format = GL_RED;
		break;
	case 2:
		format = GL_RG;
		break;
	case 3:
		format = GL_RGB;
		break;
	case 4:
		format = GL_RGBA;
		break;
	default:
		std::cout << "Unsupported channel count: " << image.channels << std::endl;
		stbi_image_free(data);
		return;
	}

	GLint internalFormat = (format == GL_RGB) ? GL_SRGB :
		(format == GL_RGBA) ? GL_SRGB_ALPHA : format;

	if (image.channels == 1) {
		GLint swizzleMask[] = { GL_RED, GL_RED, GL_RED, GL_ONE };
		glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
	}

	glTexImage2D(GL_TEXTURE_2D, 0, format, image.width, image.height, 0, format, GL_UNSIGNED_BYTE, data);

	stbi_image_free(data);
	image.loaded = true;
}

void ImageLoader::LoadGif(const char* filepath) {
	DestroyImage(&image);
	image.isGif = true;

	size_t fileSize;
	unsigned char* fileBuffer = LoadFileIntoMem(filepath, &fileSize);
	if (!fileBuffer) {
		std::cout << "Failed to read file into memory: " << filepath << std::endl;
		return;
	}

	int* delays = NULL;
	int width, height, channels, frameCount;
	unsigned char* gifFrames = stbi_load_gif_from_memory(fileBuffer, fileSize, &delays, &width, &height, &frameCount, &channels, 0);

	free(fileBuffer);

	if (!gifFrames) {
		std::cout << "Failed to load GIF from memory: " << stbi_failure_reason() << std::endl;
		STBI_FREE(delays);
		return;
	}

	for (int i = 0; i < frameCount; i++) {
		unsigned char* frameData = gifFrames + (width * height * channels * i);

		GifFrameData frame;
		frame.delay = delays[i];

		glGenTextures(1, &frame.textureID);
		glBindTexture(GL_TEXTURE_2D, frame.textureID);

		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

		GLenum format;
		switch (channels) {
		case 1: format = GL_RED; break;
		case 2: format = GL_RG; break;
		case 3: format = GL_RGB; break;
		case 4: format = GL_RGBA; break;
		default: continue;
		}

		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

		glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, frameData);
		image.frames.push_back(frame);
	}

	stbi_image_free(gifFrames);
	STBI_FREE(delays);

	image.width = width;
	image.height = height;
	image.channels = channels;
	image.loaded = true;

	return;
}

void ImageLoader::LoadVideo(const std::string& path) {
	vidPlayer.Close();
	vidPlayer.Open(path);

	image.width = vidPlayer.GetWidth();
	image.height = vidPlayer.GetHeight();
	image.channels = 4;
	image.isVideo = true;
	image.loaded = true;
	

	glGenTextures(1, &image.textureID);
	glBindTexture(GL_TEXTURE_2D, image.textureID);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.width, image.height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
}

ImageData* ImageLoader::GetImage() {
	return &image;
}

void ImageLoader::DestroyImage(ImageData* imageData) {
	if (imageData->isGif) {
		for (auto& frame : imageData->frames) {
			if (frame.textureID != 0) {
				glDeleteTextures(1, &frame.textureID);
			}
		}
		imageData->frames.clear();
	}
	else if (imageData->textureID != 0) {
		glDeleteTextures(1, &imageData->textureID);
	}

	imageData->textureID = 0;
	imageData->isGif = false;
	imageData->loaded = false;
	imageData->width = 0;
	imageData->height = 0;
	imageData->channels = 0;
	imageData->currentFrameIndex = 0;
	imageData->frameTimer = 0.0f;
	imageData->isVideo = false;

}

unsigned char* ImageLoader::LoadFileIntoMem(const char* filepath, size_t* fileSize) {
	FILE* file = fopen(filepath, "rb");
	if (!file) {
		return nullptr;
	}

	fseek(file, 0, SEEK_END);
	*fileSize = ftell(file);
	fseek(file, 0, SEEK_SET);

	unsigned char* buffer = (unsigned char*)malloc(*fileSize);
	if (!buffer) {
		fclose(file);
		return nullptr;
	}

	fread(buffer, 1, *fileSize, file);
	fclose(file);
	return buffer;
}