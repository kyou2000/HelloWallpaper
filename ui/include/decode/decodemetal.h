#pragma once
#include <string>
#include <atomic>
#include "framesolt.h"
#include <SDL3/SDL.h>

namespace Decode{
    class DecodeMetal{
        // 预览最大只要56帧
        static constexpr uint32_t viewMaxDecodeFrameNums = 56;
        public:
            DecodeMetal() = default;
            ~DecodeMetal() = default;

            bool decode(const std::string& path);
            // 映射为SDL_Texture
            static SDL_Texture *mapSDLTexture(void *pixelBuffer, SDL_Renderer *renderer);
            static void releaseCVPixelBuffer(void *pixelBuffer);
            void insertFrameToSolt(void *pixel, double pts, bool startsNewTimeline);
            VideoFrame takeFrameFromSlot();
            void stopDecoder();

            bool running() const{
                return isRunning_.load();
            }

            void runningLoop(const std::string path);

        private:
            FrameSolt solt_;
            std::atomic<bool> needStop_ {true};
            std::atomic<bool> isRunning_ {false};
            std::atomic<bool> nextStartsNewTimeline_ {false};
    };
}