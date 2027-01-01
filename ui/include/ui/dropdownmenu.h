#pragma once
#include "widget.h"
#include <vector>
#include <string>

// rect中仅有左上角起点坐标有效
namespace UI{
    class DropdownMenu : public Widget{
        public:
            explicit DropdownMenu(SDLGuard& ctx, const SDL_FRect& rect, SDLTtfGuard& ttf) :
                Widget(ctx, rect), ttf_(ttf), choseText_(ctx_, ttf){
                height_ = rect.h;
                width_ = rect.w;
            }

            void handleEvent() override;

            void addButton(const std::string& str);

            void draw() override;

            DropdownMenu& setOnceSize(int width, int height){
                height_ = height;
                width_ = width;
                rect_.w = width;
                rect_.h = height;
                return *this;
            }

            DropdownMenu& setTextSize(float size){
                textSize_ = size;
                return *this;
            }

            DropdownMenu& setTextColor(const SDL_Color& color){
                textColor_ = color;
                return *this;
            }

            DropdownMenu& setButtonHitBackgroundColor(const SDL_Color& color){
                buttonHitBackgroundColor_ = color;
                return *this;
            }

            DropdownMenu& setButtonBackgroundColor(const SDL_Color& color){
                buttonBackgroundColor_ = color;
                return *this;
            }

            DropdownMenu& setMenuVisible(bool b){
                isVisible_ = b;
                return *this;
            }

            int getMenuHitIndex() const{
                return curHitIndex_;
            }

            // 获取当前下拉菜单的点击情况
            bool isMemuSelected() const{
                return menuIsClick_;
            }

            // 处理完下拉菜单选择后一定要重置
            void resetMenuHitState(){
                menuIsClick_ = false;
            }
            
            // 设置下拉菜单当前选项名称
            DropdownMenu& setChoseitemName(const std::string& str);

        private:
            SDL_FRect getMemuIndexRect(int index);

            // 获取当前菜单的外框范围
            SDL_FRect getCurMenuRect();

        private:
            SDLTtfGuard& ttf_;
            float height_;
            float width_; // 这两个都是一个选项的大小
            Text choseText_;
            int curHitIndex_ = 0; // 默认选择索引0
            std::vector<Text> menus_;
            float textSize_ = 18.0f;
            SDL_Color textColor_ = { 0, 0, 0, 255 };
            SDL_Color buttonHitBackgroundColor_ = { 255, 255, 255, 255 };
            SDL_Color buttonBackgroundColor_ = { 150, 150, 150, 255 };
            SDL_FRect onMousePos_{};
            bool isBaseWindowClick_ = false;
            bool isMouseOn_ = false;
            bool isFirstClick_ = true;
            bool menuIsClick_ = false;
            bool needShowMenu_ = false;
    };
}