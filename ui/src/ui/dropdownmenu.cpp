#include "ui/dropdownmenu.h"

namespace UI{
    void DropdownMenu::addButton(const std::string& str){
        const int curIndex = menus_.size();
        SDL_FRect textRect = {rect_.x, rect_.y + (curIndex + 1) * height_, width_, height_ };
        menus_.emplace_back(Text(ctx_, getRealRect(textRect, { 0.1f, 0.02f, 1.0f, 1.0f}), 
                            ttf_, str, textColor_, textSize_));
    }

    DropdownMenu& DropdownMenu::setChoseitemName(const std::string& str){
        choseText_.setRect(rect_);
        choseText_.reset(str, textColor_, textSize_);
        return *this;
    }

    void DropdownMenu::handleEvent(){
        if (!isVisible_) return;
        if (ctx_.isContains(rect_) && ctx_.isLeftMouseClick()){
            isBaseWindowClick_ = true;

        } else if(ctx_.isLeftMouseClick() && !ctx_.isContains(getCurMenuRect()) 
                            && !ctx_.isContains(rect_)){
            isBaseWindowClick_ = false;

        }

        if (isBaseWindowClick_){
            bool menuOnMouse = false;
            const int size = menus_.size();
            for (int i = 0; i < size; ++i){
                const SDL_FRect rect = getMemuIndexRect(i);
                if (ctx_.isContains(rect)){
                    menuOnMouse = true;
                    onMousePos_ = rect;
                    break;
                }
            }

            if (menuOnMouse){
                isMouseOn_ = true;
                for (int i = 0; i < size; ++i){
                    if (ctx_.isContains(getMemuIndexRect(i)) &&
                                ctx_.isLeftMouseClick()){
                        curHitIndex_ = i;
                        menuIsClick_ = true;
                        isBaseWindowClick_ = false;
                        break;
                    }
                }

            } else {
                isMouseOn_ = false;
            }
        }
        
    }

    void DropdownMenu::draw(){
        if (!isVisible_) return;
        // 显示框
        drawFRect(ctx_.render(), getScaleRect(rect_, ctx_.scale()), 
                                buttonBackgroundColor_);
        choseText_.draw();

        if (isBaseWindowClick_){
            SDL_FRect menuContainerRect = getCurMenuRect();
            drawFRect(ctx_.render(), getScaleRect(menuContainerRect, ctx_.scale()), 
                                buttonBackgroundColor_);
            if (isMouseOn_){
                drawFRect(ctx_.render(), getScaleRect(onMousePos_, ctx_.scale()), 
                                buttonHitBackgroundColor_);
            }

            for (auto& t : menus_){
                t.draw();
            }
        }    
    }

    SDL_FRect DropdownMenu::getMemuIndexRect(int index){
        return { rect_.x, rect_.y + (index + 1) * height_, width_, height_ };
    }

    SDL_FRect DropdownMenu::getCurMenuRect(){
        const int curSize = menus_.size();
        if (curSize == 0){
            return {};
        }
        const float height = static_cast<float>(curSize) * height_;
        return SDL_FRect{ rect_.x, rect_.y + height_, width_, height };
    }
}