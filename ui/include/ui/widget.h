#pragma once
#include "sdlctx.h"
#include <optional>

namespace UI{
    class Widget{
        public:
            explicit Widget(SDLGuard& ctx, const SDL_FRect& rect) : 
                                            ctx_(ctx), rect_(rect){}
            virtual ~Widget() = default;

            Widget(Widget&& other) noexcept :
                ctx_(other.ctx_), rect_(other.rect_){}

            virtual void handleEvent() = 0;
            virtual void draw() = 0;
            void setVisible(bool b){
                isVisible_ = b;
            }

            bool isContains(const SDL_FPoint& point) const{
                return contains(rect_, point);
            }
        
        protected:
            SDL_FRect rect_;
            SDLGuard& ctx_;
            bool isVisible_ = true;
    }; 

    // 文字类
    // ctx      ： SDL上下文
    // rect     ： 只有前两个参数有效，x和y用于定位起始位置，宽高由文字实际的大小决定
    // ttf      ： SDLttf上下文
    // str      ： 文字内容
    // color    ： 文字颜色
    // textSize ： 文字大小
    class Text : public Widget{
        public:
            explicit Text(SDLGuard& ctx, SDLTtfGuard& ttf) : Widget(ctx, {}), ttf_(ttf){}

            explicit Text(SDLGuard& ctx, const SDL_FRect& rect, SDLTtfGuard& ttf, 
                const std::string& str, const SDL_Color& color, float textSize) :
                    Widget(ctx, rect),  ttf_(ttf){
                str_ = str;
                color_ = color;
                textInit(textSize);
            }

            ~Text() {
                if (texture_){
                    SDL_DestroyTexture(texture_);
                    texture_ = nullptr;
                }
            }

            Text(const Text&) = delete;
            Text& operator=(const Text&) = delete;
            Text(Text&& other) noexcept :
                Widget(std::move(other)), ttf_(other.ttf_),
                str_(std::move(other.str_)), color_(other.color_),
                texture_(other.texture_){
                other.texture_ = nullptr;
            }

            void handleEvent() override {}
            void draw() override;

            void reset(const std::string& str, const SDL_Color& color, float textSize);

            void setRect(const SDL_FRect& rect){
                rect_ = rect;
            }

            SDL_FRect getRect() const{
                return rect_;
            }

            void setPosition(float x, float y){
                rect_.x = x;
                rect_.y = y;
            }

            // 查询文字是否有效
            bool textIsAvilible() const{
                return texture_ != nullptr;
            }

        private:
            void textInit(float textSize);

        private:
            SDLTtfGuard& ttf_;
            std::string str_;
            SDL_Color color_;
            SDL_Texture *texture_ = nullptr;
    };

    // 按钮类
    class Button : public Widget{
        public:
           explicit Button(SDLGuard& ctx, const SDL_FRect& rect) : Widget(ctx, rect) {}

           explicit Button(SDLGuard& ctx, SDLTtfGuard& ttf, const SDL_FRect& rect, const std::string& label) : Widget(ctx, rect),
                label_(std::in_place, ctx, getRealRect(rect, { 0.15f, 0.05f, 0.7f, 0.7f }), ttf, label, SDL_Color{ 255, 255, 255, 255 }, 18) {}

           explicit Button(SDLGuard& ctx, const SDL_FRect& rect, void *argv, std::function<void(void *argv)> onClick) :
                           Widget(ctx, rect){
                onClick_ = std::move(onClick);
                argv_ = argv;
            } 
          
           ~Button() = default;

            void setOnClick(void *argv, std::function<void(void *argv)> h){
                onClick_ = std::move(h);
                argv_ = argv;
            }

            void handleEvent() override;

            void draw() override;

            // 设置按钮是否可使用
            void setButtonState(bool could){
                couldClicked_ = could;
            }

            void reset(const SDL_Color& textColor, 
                const std::string& text, float textSize, const SDL_FRect& buttonRect);

        private:
            std::optional<Text> label_;
            std::function<void(void *argv)> onClick_;
            void *argv_ = nullptr;
            bool onMouse_ = false;
            bool couldClicked_ = true;
    };

    // 长方形
    class RectWidget : public Widget{
        public:
            explicit RectWidget(SDLGuard& ctx, const SDL_FRect& rect, const SDL_Color& color) :
                Widget(ctx, rect){
                color_ = color;
            }

            ~RectWidget() = default;

            RectWidget(RectWidget&&) noexcept = default;

            void handleEvent() override {}

            void draw() override;

            SDL_FRect getRect() const {
                return rect_;
            }

            SDL_Color getColor() const {
                return color_;
            }

        private:
            SDL_Color color_;
    };

    // 退出标志
    // rect为父控件的大小
    class CloseButton : public Widget{
        public:
            explicit CloseButton(SDLGuard& ctx, const SDL_FRect& rect) :
                Widget(ctx, rect){
                    // 计算子控件在父控件中的位置
                    // 跨平台统一使用靠右侧标志
                    const float h = rect_.h;
                    const float w = h * 0.6f;
                    const float top = h * 0.2f;
                    const float right = (1.f - 0.007f) * rect_.w;
                    
                    closeRect = { right - w, top, w, w };
                    maxRect = { closeRect.x - w - 13.f, top, w, w };
                    miniRect = { maxRect.x - w - 13.f, top, w, w };
                    
                }

            ~CloseButton() = default;

            void handleEvent() override;

            void draw() override;

            SDL_FRect getCloseRect() const {
                return closeRect;
            }

            SDL_FRect getMiniRect() const {
                return miniRect;
            }

            SDL_FRect getMaxRect() const {
                return maxRect;
            }

            void setcloseFunction(void *data, std::function<void(void *)> closeFunc){
                closeFunc_ = std::move(closeFunc);
                closeData_ = data;
            }

            void setminiFunction(void *data, std::function<void(void *)> miniFunc){
                miniFunc_ = std::move(miniFunc);
                miniData_ = data;
            }

        private:
            SDL_FRect closeRect;
            SDL_FRect miniRect;
            SDL_FRect maxRect;
            bool isMouseOn = false;
            std::function<void(void *)> closeFunc_;
            void *closeData_ = nullptr;
            std::function<void(void *)> miniFunc_;
            void *miniData_ = nullptr;
    }; 
    
    // 直接绘制矩形
    static inline void drawFRect(SDL_Renderer *render, const SDL_FRect& rect, 
                                const SDL_Color& color){
        SDL_SetRenderDrawColor(render, color.r, 
                        color.g, color.b, color.a);
        SDL_RenderFillRect(render, &rect);
    }
}
