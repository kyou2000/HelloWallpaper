#include "ui/rightclickmenu.h"

namespace UI{
    void RightClickMenu::handleEvent(){
        if (!isVisible_) return; 
        if (ctx_.isLeftMouseClick() && ctx_.isContains(rect_)){
            if (onClick_){
                onClick_(data_);
            }
        }
    }

    void RightClickMenu::draw(){
        if (!isVisible_) return;
        SDL_FRect drawRect = getScaleRect(rect_, ctx_.scale());
        SDL_SetRenderDrawColor(ctx_.render(), 255, 255, 255, 255);
        SDL_RenderFillRect(ctx_.render(), &drawRect);
        text_.draw();
    }
}