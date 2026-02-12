#include "VideoPlayer.h"
#include <iostream>

VideoPlayer::VideoPlayer() {}
VideoPlayer::~VideoPlayer() { Close(); }

bool VideoPlayer::Open(const std::string& path) {
    Close();

    if (avformat_open_input(&formatCtx, path.c_str(), nullptr, nullptr) < 0) {
        std::cerr << "Failed to open file\n";
        return false;
    }

    if (avformat_find_stream_info(formatCtx, nullptr) < 0) {
        std::cerr << "Failed to find stream info\n";
        return false;
    }

    for (unsigned i = 0; i < formatCtx->nb_streams; ++i) {
        if (formatCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoStreamIndex = i;
            break;
        }
    }

    if (videoStreamIndex < 0) {
        std::cerr << "No video stream found\n";
        return false;
    }

    if (!OpenDecoder())
        return false;

    av_dump_format(formatCtx, videoStreamIndex, path.c_str(), 0);

    if (!DecodeFirstFrame()) {
        std::cerr << "Failed to decode first frame\n";
        Close();
        return false;
    }

    isOpen = true;
    return true;
}

bool VideoPlayer::OpenDecoder() {
    AVStream* stream = formatCtx->streams[videoStreamIndex];

    const AVCodec* codec = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!codec) {
        std::cerr << "Unsupported codec\n";
        return false;
    }

    codecCtx = avcodec_alloc_context3(codec);
    avcodec_parameters_to_context(codecCtx, stream->codecpar);

    if (avcodec_open2(codecCtx, codec, nullptr) < 0) {
        std::cerr << "Failed to open codec\n";
        return false;
    }

    frame = av_frame_alloc();
    if (!frame)
        return false;

    return true;
}

bool VideoPlayer::DecodeFirstFrame() {
    avcodec_flush_buffers(codecCtx);
    av_seek_frame(formatCtx, videoStreamIndex, 0, AVSEEK_FLAG_BACKWARD);

    AVPacket* packet = av_packet_alloc();

    while (av_read_frame(formatCtx, packet) >= 0) {
        if (packet->stream_index == videoStreamIndex) {
            if (avcodec_send_packet(codecCtx, packet) < 0) {
                av_packet_unref(packet);
                continue;
            }

            int ret = avcodec_receive_frame(codecCtx, frame);
            if (ret == 0) {
                width = frame->width;
                height = frame->height;

                std::cout << "Decoded video size: "
                    << width << "x" << height << "\n";

                InitScalerFromFrame();

                ConvertFrame();

                av_packet_unref(packet);
                av_packet_free(&packet);
                return true;
            }
        }
        av_packet_unref(packet);
    }

    av_packet_free(&packet);
    return false;
}

void VideoPlayer::InitScalerFromFrame() {
    if (swsCtx)
        return;

    rgbaFrame = av_frame_alloc();

    int bufferSize = av_image_get_buffer_size(
        AV_PIX_FMT_RGBA,
        width,
        height,
        1
    );

    rgbaBuffer = (uint8_t*)av_malloc(bufferSize);

    av_image_fill_arrays(
        rgbaFrame->data,
        rgbaFrame->linesize,
        rgbaBuffer,
        AV_PIX_FMT_RGBA,
        width,
        height,
        1
    );

    swsCtx = sws_getContext(
        width,
        height,
        (AVPixelFormat)frame->format,
        width,
        height,
        AV_PIX_FMT_RGBA,
        SWS_BILINEAR,
        nullptr,
        nullptr,
        nullptr
    );

    std::cout << "Scaler initialized from format: "
        << av_get_pix_fmt_name((AVPixelFormat)frame->format)
        << "\n";
}

void VideoPlayer::ConvertFrame() {
    sws_scale(
        swsCtx,
        frame->data,
        frame->linesize,
        0,
        frame->height,
        rgbaFrame->data,
        rgbaFrame->linesize
    );
}

bool VideoPlayer::DecodeNextFrame() {
    if (!isOpen)
        return false;

    AVPacket* packet = av_packet_alloc();

    while (av_read_frame(formatCtx, packet) >= 0) {
        if (packet->stream_index == videoStreamIndex) {
            if (avcodec_send_packet(codecCtx, packet) == 0) {
                if (avcodec_receive_frame(codecCtx, frame) == 0) {
                    ConvertFrame();
                    av_packet_unref(packet);
                    av_packet_free(&packet);
                    return true;
                }
            }
        }
        av_packet_unref(packet);
    }

    // Loop
    av_seek_frame(formatCtx, videoStreamIndex, 0, AVSEEK_FLAG_BACKWARD);
    avcodec_flush_buffers(codecCtx);

    av_packet_free(&packet);
    return false;
}

void VideoPlayer::Close() {
    if (!formatCtx)
        return;

    sws_freeContext(swsCtx);
    swsCtx = nullptr;

    av_free(rgbaBuffer);
    rgbaBuffer = nullptr;

    av_frame_free(&rgbaFrame);
    av_frame_free(&frame);

    avcodec_free_context(&codecCtx);
    avformat_close_input(&formatCtx);

    width = height = 0;
    videoStreamIndex = -1;
    isOpen = false;
}