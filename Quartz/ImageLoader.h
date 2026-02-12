#pragma once
#include <vector>
#include <string>
#include <glad/glad.h>
#include "VideoPlayer.h"

struct GifFrameData {
    GLuint textureID;
    int delay;
};

struct ImageData {
    std::vector<GifFrameData> frames;
    GLuint textureID = 0;
    int width = 0, height = 0, channels = 0;
    bool isGif = false;
    bool loaded = false;
    int currentFrameIndex = 0;
    float frameTimer = 0.0f;
    bool isVideo = false;
};

class ImageLoader {
public:
    static void LoadImage(const char* filepath);
    static void LoadGif(const char* filepath);
    static void LoadVideo(const std::string& path);

    static ImageData* GetImage();

    static void DestroyImage(ImageData* imageData);
    static VideoPlayer vidPlayer;
private:
    static ImageData image;
   
    static unsigned char* LoadFileIntoMem(const char* filepath, size_t* filesize);
};
