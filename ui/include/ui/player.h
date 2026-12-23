#pragma once
#include "widget.h"
#include "decode/decodemetal.h"
#include <chrono>
#include <thread>

// 用于播放动态壁纸内容，异步解码需要自行控制
// 采用延迟释放上一帧的数据方式
namespace UI{
    class Player : public Widget{
        public:
            Player(SDLGuard& ctx, const SDL_FRect& rect, Decode::DecodeMetal& decoder) : Widget(ctx, rect),
                    decoder_(decoder){}

            ~Player() = default;

            void shouldPresentFrame(const Decode::VideoFrame& frame);

            void handleEvent() override{}

            void draw() override;

            void cleanPreFrame();

            void stop();

            void setType(int type){
                type_ = type;
            }

            // 界面最小化的停止，只针对视频
            void miniStop();

            void setTexture(void *data, int width, int hight);

        private:
            Decode::DecodeMetal& decoder_;
            SDL_Texture *curVideoTexture_ = nullptr;
            SDL_Texture *preVideoTexture_ = nullptr;
            Decode::VideoFrame curFrame_{};
            Decode::VideoFrame preFrame_{};
            std::chrono::steady_clock::time_point firstFrameWallTime_{};
            double firstFramePts_ = 0.0;
            int type_;
            bool presentationClockInitialized_ = false;
    };
}