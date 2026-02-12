#pragma once
#include <string>
#include <vector>
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libavutil/imgutils.h>
#include <libavutil/time.h>
#include <libswscale/swscale.h>
}

#include <glad/glad.h>

class VideoPlayer {
public:
	VideoPlayer();
	~VideoPlayer();

	bool Open(const std::string& filepath);
	void Close();

	bool IsOpen() const { return isOpen; }

	const uint8_t* GetFrameData() const { return rgbaBuffer; }
	int GetWidth() const { return width; }
	int GetHeight() const { return height; }

	bool DecodeFirstFrame();
	bool DecodeNextFrame();
	
	bool OpenDecoder();

	bool isOpen = false;

	void ConvertFrame();
	void InitScalerFromFrame();

	AVFormatContext* formatCtx = nullptr;
	AVCodecContext* codecCtx = nullptr;
	SwsContext* swsCtx = nullptr;

	int videoStreamIndex = -1;
	int width = 0;
	int height = 0;

	AVFrame* frame = nullptr;
	AVFrame* rgbaFrame = nullptr;
	uint8_t* rgbaBuffer = nullptr;
};
