#pragma once

#include "widget.h"

namespace UI{
    class RightClickMenu : public Widget{
        public:
            explicit RightClickMenu(SDLGuard& ctx, const SDL_FRect& rect, SDLTtfGuard& ttf) : 
                        Widget(ctx, rect), text_(ctx, getRealRect(rect, {0.01, 0.01, 1.0, 1.0}), ttf, "删除", { 0, 0, 0, 255 }, 18){}
            
            ~RightClickMenu() = default;

            void setOnClick(void *data, std::function<void(void *)> h){
                onClick_ = std::move(h);
                data_ = data;
            }

            // 每次在右击鼠标的时候需要重新设置
            void setPoint(const SDL_FPoint& point){
                rect_.x = point.x;
                rect_.y = point.y;
                text_.setPosition(point.x + 4.0f, point.y + 4.0f);
            }

            void handleEvent() override;

            void draw() override;

        private:
            std::function<void(void *)> onClick_;
            void *data_ = nullptr;
            Text text_;
    };
}
