#include "ui/player.h"

namespace UI{
    void Player::shouldPresentFrame(const Decode::VideoFrame& frame){
        const auto now = std::chrono::steady_clock::now();
        if (frame.startsNewTimeline || !presentationClockInitialized_) {
            presentationClockInitialized_ = true;
            firstFramePts_ = frame.pts;
            firstFrameWallTime_ = now;
            return;
        }

        const double pts = frame.pts;

        const auto frameTimeOffset = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
            std::chrono::duration<double>(pts - firstFramePts_)
        );
        const auto targetWallTime = firstFrameWallTime_ + frameTimeOffset;
        if (targetWallTime > now) {
            std::this_thread::sleep_until(targetWallTime);
        }
    }

    void Player::draw(){
        // 零拷贝方式获取的SDL纹理不用进行Update，直接拿到纹理后绘制
        if (type_ == WALLPAPER_DYNAMIC){
            cleanPreFrame();
            if (!isVisible_) return;
            curFrame_ = decoder_.takeFrameFromSlot();
            SDL_FRect drawRect = getScaleRect(rect_, ctx_.scale());
            if (curFrame_.pixel == nullptr){
                SDL_SetRenderDrawColor(ctx_.render(), 0, 0, 0, 255);
                SDL_RenderFillRect(ctx_.render(), &drawRect);
                return;
            }
            shouldPresentFrame(curFrame_);
            SDL_Texture *curVideoTexture_ = Decode::DecodeMetal::mapSDLTexture(curFrame_.pixel, ctx_.render());
            if (curVideoTexture_) {
                SDL_RenderTexture(ctx_.render(), curVideoTexture_, NULL, &drawRect);
            }
            preFrame_ = curFrame_;
            preVideoTexture_ = curVideoTexture_;
        } else {
            if (!isVisible_) return;
            SDL_FRect drawRect = getScaleRect(rect_, ctx_.scale());
            // 更新静态图展示
            SDL_RenderTexture(ctx_.render(), preVideoTexture_, NULL, &drawRect);
        }
    }

    void Player::cleanPreFrame(){
        if (preFrame_.pixel && type_ == WALLPAPER_DYNAMIC){
            Decode::DecodeMetal::releaseCVPixelBuffer(preFrame_.pixel);
            preFrame_.pixel = nullptr;
        }

        if (preVideoTexture_){
            SDL_DestroyTexture(preVideoTexture_);
            preVideoTexture_ = nullptr;
        }
    }

    void Player::miniStop(){
        if (type_ == WALLPAPER_DYNAMIC){
            decoder_.stopDecoder();
            if (preFrame_.pixel){
                Decode::DecodeMetal::releaseCVPixelBuffer(preFrame_.pixel);
                preFrame_.pixel = nullptr;
            }

            if (preVideoTexture_){
                SDL_DestroyTexture(preVideoTexture_);
                preVideoTexture_ = nullptr;
            }
        }
    }

    void Player::stop(){
        decoder_.stopDecoder();
        cleanPreFrame();
    }

    void Player::setTexture(void *data, int width, int hight){
        if (!data || width <= 0 || hight <= 0){
            return;
        }

        if (!preVideoTexture_){
            preVideoTexture_ = SDL_CreateTexture(ctx_.render(), SDL_PIXELFORMAT_RGBA32,
                SDL_TEXTUREACCESS_STREAMING, width, hight);
        }
        
        if (!preVideoTexture_){
            SDL_Log("create texture failed: %s", SDL_GetError());
            return;
        }

        if (!SDL_UpdateTexture(preVideoTexture_, nullptr, data,
                width * 4)){
            SDL_Log("update texture failed: %s", SDL_GetError());
        }
    }
}
