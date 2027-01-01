#include "ui/widget.h"

namespace UI{
    void Button::handleEvent(){
        if (!isVisible_) return;
        if (ctx_.isContains(rect_) && couldClicked_){
            onMouse_ = true;
            if (ctx_.isLeftMouseClick() && onClick_){
                onClick_(argv_);
            }
        } else {
            onMouse_ = false;
        }
    }

    void Button::draw(){
        if (!isVisible_) return;
        SDL_FRect drawRect = getScaleRect(rect_, ctx_.scale());
        if (onMouse_){
            SDL_SetRenderDrawColor(ctx_.render(), 80, 80, 100, 255);
        } else {
            SDL_SetRenderDrawColor(ctx_.render(), 40, 40, 60, 255);
        }
        
        SDL_RenderFillRect(ctx_.render(), &drawRect);
        if (label_){
            label_->draw();
        }
    }

    void Button::reset(const SDL_Color& textColor, 
                const std::string& text, float textSize, const SDL_FRect& buttonRect){
        rect_ = buttonRect;
        if (label_){
            label_->setRect(getRealRect(rect_, { 0.15f, 0.05f, 0.7f, 0.7f }));
            label_->reset(text, textColor, textSize);
        }
    }

    void Text::textInit(float textSize){
        reset(str_, color_, textSize);
    }
    
    void Text::draw(){
        if (!isVisible_ || !textIsAvilible()) return;
        SDL_FRect drawRect = getScaleRect(rect_, ctx_.scale());
        ttf_.drawText(texture_, drawRect);
    }

    void Text::reset(const std::string& str, const SDL_Color& color, float textSize){
        if (texture_){
            SDL_DestroyTexture(texture_);
        }

        str_ = str;
        color_ = color;
        ttf_.setTextSize(textSize);
        auto [texture, extent] = ttf_.getSDLTexture(str_, color_);
        texture_ = texture;
        rect_.w = extent.width;
        rect_.h = extent.height;
    }

    void RectWidget::draw(){
        if (!isVisible_) return;
        SDL_FRect drawRect = getScaleRect(rect_, ctx_.scale());
        SDL_SetRenderDrawColor(ctx_.render(), color_.r, color_.g, color_.b, color_.a);
        SDL_RenderFillRect(ctx_.render(), &drawRect);
    }

    void CloseButton::handleEvent(){
        if (!isVisible_) return;
        const bool click_ = ctx_.isLeftMouseClick();
        if (ctx_.isContains(closeRect)){
            isMouseOn = true;
            if (click_){
                ctx_.setCloseState();
                if (closeFunc_){
                    closeFunc_(closeData_);
                }
            }
        } else if (ctx_.isContains(maxRect)){
            isMouseOn = true;
        } else if (ctx_.isContains(miniRect)){
            isMouseOn = true;
            if (click_){
                isMouseOn = false;
                if (miniFunc_){
                    miniFunc_(miniData_);
                }
                ctx_.setWindowMinimized();
            }
        } else {
            isMouseOn = false;
        }
    }

    void CloseButton::draw(){
        if (!isVisible_) return;
        SDL_FRect drawCloseRect = getScaleRect(closeRect, ctx_.scale());
        SDL_FRect drawMiniRect = getScaleRect(miniRect, ctx_.scale());
        SDL_FRect drawMaxRect = getScaleRect(maxRect, ctx_.scale());
        if (isMouseOn){
            SDL_SetRenderDrawColor(ctx_.render(), 255, 0, 0, 255);
            SDL_RenderFillRect(ctx_.render(), &drawCloseRect);
            SDL_SetRenderDrawColor(ctx_.render(), 80, 80, 80, 255);
            SDL_RenderFillRect(ctx_.render(), &drawMaxRect);
            SDL_SetRenderDrawColor(ctx_.render(), 0, 255, 0, 255);
            SDL_RenderFillRect(ctx_.render(), &drawMiniRect);
            
        } else {
            SDL_SetRenderDrawColor(ctx_.render(), 80, 80, 80, 255);
            SDL_RenderFillRect(ctx_.render(), &drawCloseRect);
            SDL_RenderFillRect(ctx_.render(), &drawMiniRect);
            SDL_RenderFillRect(ctx_.render(), &drawMaxRect);
        }
    }
}