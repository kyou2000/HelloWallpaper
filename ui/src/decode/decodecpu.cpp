#include "decode/decodecpu.h"
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
}
namespace Decode{
    static constexpr int scaleHeight = 320;

    void VideoDecoder::decodeOnce(const std::string& videoPath, FrameData& frameData){
        AVFormatContext *fmtCtx = nullptr;
        if (avformat_open_input(&fmtCtx, videoPath.c_str(), nullptr, nullptr) < 0) return;
        if (avformat_find_stream_info(fmtCtx, nullptr) < 0) {
            avformat_close_input(&fmtCtx);
            return;
        }

        int videoIndex = av_find_best_stream(fmtCtx, AVMEDIA_TYPE_VIDEO, -1, -1, nullptr, 0);
        if (videoIndex < 0) {
            avformat_close_input(&fmtCtx);
            return;
        }
        // 获取到视频流
        AVStream* videoStream = fmtCtx->streams[videoIndex];

        AVCodecParameters *codecpar = fmtCtx->streams[videoIndex]->codecpar;
        const AVCodec *codec = avcodec_find_decoder(codecpar->codec_id);
        if (!codec) {
            avformat_close_input(&fmtCtx);
            return;
        }

        AVCodecContext *codecCtx = avcodec_alloc_context3(codec);
        avcodec_parameters_to_context(codecCtx, codecpar);
        if (avcodec_open2(codecCtx, codec, nullptr) < 0) {
            avcodec_free_context(&codecCtx);
            avformat_close_input(&fmtCtx);
            return;
        } 

        // 单线程解码
        codecCtx->thread_count = 1;

        // 原始视频的大小
        const int orgWidth = codecCtx->width;
        const int orgHeight = codecCtx->height;

        // 将原始视频帧大小以固定宽度进行缩放
        const float scale = static_cast<float>(scaleHeight) / static_cast<float>(orgHeight);
        const int scaleWidth = static_cast<int>(static_cast<float>(orgWidth) * scale);
        if (orgWidth <= 0 || orgHeight <= 0 || scaleWidth <= 0.0f){
            avcodec_free_context(&codecCtx);
            avformat_close_input(&fmtCtx);
            return;
        }


        SwsContext *swsCtx = sws_getContext(
            orgWidth, orgHeight, codecCtx->pix_fmt,
            scaleWidth, scaleHeight, AV_PIX_FMT_RGBA,
            SWS_BILINEAR, nullptr, nullptr, nullptr
        );

        AVFrame *frame = av_frame_alloc();
        AVPacket *pkt = av_packet_alloc();
        AVFrame *rgbaFrame = av_frame_alloc();


        rgbaFrame->format = AV_PIX_FMT_RGBA;
        rgbaFrame->width  = scaleWidth;
        rgbaFrame->height = scaleHeight;

        if (av_frame_get_buffer(rgbaFrame, 0) < 0){
            printf("get buffer error\n");
        }

        int bufSize = av_image_get_buffer_size(AV_PIX_FMT_RGBA, scaleWidth, scaleHeight, 1);
        if (bufSize <= 0){
            avcodec_free_context(&codecCtx);
            avformat_close_input(&fmtCtx);
            return;
        }

        frameData.alloc(bufSize);
        if (!frameData.data){
            avcodec_free_context(&codecCtx);
            avformat_close_input(&fmtCtx);
            return;
        }
        frameData.height = scaleHeight;
        frameData.width = scaleWidth;
        frameData.dataSize = bufSize;

        // 循环解码
        // 这里注意第一帧不一定是完整的解码数据，需要一个标记进行判断
        bool getFrame = false;
        while (av_read_frame(fmtCtx, pkt) >= 0){
            if (pkt->stream_index == videoIndex) {
                if (avcodec_send_packet(codecCtx, pkt) == 0){
                    while (avcodec_receive_frame(codecCtx, frame) == 0){
                        // 图像转换
                        sws_scale(swsCtx,
                                (const uint8_t *const *)frame->data, frame->linesize,
                                0, codecCtx->height,
                                rgbaFrame->data, rgbaFrame->linesize);
                        
                        // 拷贝数据到我的buffer中
                        for (int i = 0; i < scaleHeight; ++i){
                            memcpy(frameData.data + i * scaleWidth * 4, 
                                rgbaFrame->data[0] + i * rgbaFrame->linesize[0], 
                                scaleWidth * 4);
                        }
                        
                        getFrame = true;
                        av_frame_unref(frame);
                        av_frame_unref(rgbaFrame);
                        break;
                    } 
                }
                av_packet_unref(pkt);
            }
            if (getFrame)
                    break;
        }

        // flush decoder
        avcodec_send_packet(codecCtx, nullptr);
        while (avcodec_receive_frame(codecCtx, frame) == 0){
            av_frame_unref(frame);
        }

        av_packet_free(&pkt);
        av_frame_free(&frame);
        av_frame_free(&rgbaFrame);
        sws_freeContext(swsCtx);
        avcodec_free_context(&codecCtx);
        avformat_close_input(&fmtCtx);
    }
}
