#pragma once
#include "utils/utils.h"
#include "ui/widget.h"
#include <vector>


// 封装为统一的dock栏
namespace UI{
    class Dock : public Widget{
        public:
            explicit Dock(SDLGuard& ctx, SDLTtfGuard& ttf, const SDL_FRect& rect) : ctx_(ctx),
                Widget(ctx, rect),
                dockRect_(rect), ttf_(ttf),
                dock_(ctx_, dockRect_, { 30, 30, 45, 255 }),
                name_(ctx_, getRealRect(dockRect_, { 0.01f, 0.1f, 0, 0 }), ttf_, 
                                "hello壁纸", { 255, 255, 255, 255 }, 26.f),
                closeButton_(ctx_, dockRect_){}

            ~Dock() = default;

            void setSDLHitCallback(){
                rects_.push_back(closeButton_.getCloseRect());
                rects_.push_back(closeButton_.getMiniRect());
                rects_.push_back(closeButton_.getMaxRect());
                hitMsg_ = { dockRect_, std::move(rects_) };
                ctx_.setSDLHitCallback(hitMsg_);
            }

            void handleEvent() override{
                closeButton_.handleEvent();
            }

            void draw() override{
                dock_.draw();
                closeButton_.draw();
                name_.draw();
            }

            SDL_FRect getRect() const {
                return dockRect_;
            }

            void setCloseFunc(void *data, std::function<void(void *)> h){
                closeButton_.setcloseFunction(data, h);
            }

            void setMinimezedFunc(void *data, std::function<void(void *)> h){
                closeButton_.setminiFunction(data, h);
            }

        private:
            SDLGuard& ctx_;
            SDLTtfGuard& ttf_;
            const SDL_FRect& dockRect_;
            SDLHitMessage hitMsg_;
            RectWidget dock_;
            Text name_;
            CloseButton closeButton_;
            std::vector<SDL_FRect> rects_;

    };
}