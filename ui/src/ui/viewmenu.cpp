#include "ui/viewmenu.h"
#include <iostream>

namespace UI{

    void ViewMenuPort::handleEvent(){
        if (ctx_.isContains(rect_)){
            onMouse_ = true;
            if (ctx_.isLeftMouseClick() && onClick_ && onClickFuncState_){
                onClick_(data_);
            }
            
        } else {
            onMouse_ = false;
        }
    }

    void ViewMenuPort::draw(){
        background_.draw();
        // 绘制纹理
        if (hasTexture_){
            SDL_FRect drawTexture = getScaleRect(rect_, ctx_.scale());
            SDL_RenderTexture(ctx_.render(), texture_, NULL, &drawTexture);
        }
        
        // 设置透明颜色混合
        if (onMouse_){
            SDL_SetRenderDrawBlendMode(ctx_.render(), SDL_BLENDMODE_BLEND);
            textRect_.draw();
            SDL_SetRenderDrawBlendMode(ctx_.render(), SDL_BLENDMODE_NONE);
            text_.draw();
        }
    }

    void ViewMenuPort::updateTexture(const Decode::FrameData& frameData){
        if (!frameData.data || frameData.width <= 0 || frameData.height <= 0){
            return;
        }

        if (!texture_){
            texture_ = SDL_CreateTexture(ctx_.render(), SDL_PIXELFORMAT_RGBA32,
                SDL_TEXTUREACCESS_STREAMING, frameData.width, frameData.height);
        }

        if (!texture_){
            SDL_Log("create texture failed: %s", SDL_GetError());
            return;
        }

        if (!SDL_UpdateTexture(texture_, nullptr, frameData.data,
                frameData.width * 4)){
            SDL_Log("update texture failed: %s", SDL_GetError());
        }
        hasTexture_ = true;
    }

    void ViewMenu::handleEvent(){
        if (!isVisible_) return;
        for (int i = 0; i < ports_.size(); i++){
            const SDL_FPoint point = ctx_.getMousePoint();
            // 判断鼠标右键点击
            const bool isLeftMouseClick = ctx_.isLeftMouseClick();
            const bool isRightMouseClick = ctx_.isRightMouseClick();
            const SDL_FRect portRect = ports_[i].getRect();

            if (contains(portRect, point) &&
                    ctx_.isRightMouseClick()){
                rightClick_.setPoint(point);
                rightClick_.setVisible(true);
                hitIndex_ = i;
            } else if (isLeftMouseClick){
                if (contains(portRect, point)){
                    hitIndex_ = i;
                }

                if (!rightClick_.isContains(point)){
                    rightClick_.setVisible(false);
                    ports_[i].setOnClickFuncState(true);
                } else {
                    ports_[i].setOnClickFuncState(false);
                }
                
            }

            ports_[i].handleEvent();
        }

        rightClick_.handleEvent();
        pre_.handleEvent();
        next_.handleEvent();
    }

    void ViewMenu::draw(){
        if (!isVisible_) return;
        for (auto& p : ports_){
            p.draw();
        }

        rightClick_.draw();
        pre_.draw();
        pageNum_.draw();
        next_.draw();
    }

    int ViewMenu::createViewPort(SDLGuard& ctx, SDLTtfGuard& ttf, 
                        const std::string& label, void *data, const Files::FileInfo& info){
        int curIndex = ports_.size();
        int line = curIndex / rowSize;
        int row = curIndex % rowSize;

        SDL_FRect portRect = getRealRect(rect_, {
            row * (wViewRatio + wSpaceRatio),
            line * (hViewRatio + hSpaceRatio),
            wViewRatio,
            hViewRatio
        });

        ViewMenuPort view(ctx, ttf, portRect, label);
        view.setOnClick(data, [this, label, info](void *data_){
            ViewInfoPage *vip = static_cast<ViewInfoPage *>(data_);
            vip->tag = true;
            vip->curName = label;
            vip->type = info.type;
            vip->path = info.filePath;
        });

        view.setFileInfo(info);
        ports_.push_back(std::move(view));
        return curIndex;
    }

    // 上限也为一页最多展示的数量
    void ViewMenu::createViewPortFromFileInfos(SDLGuard& ctx, SDLTtfGuard& ttf, 
                    const std::vector<Files::FileInfo> &infos, void *data){
        const int start = curPage_ * 9;
        const int end = std::min(static_cast<int>(infos.size()), start + pageSize);
        for (int i = start; i < end; ++i){
            createViewPort(ctx, ttf, Files::getWallpaperName(infos[i].filePath), data, infos[i]);
        }
    }

    std::vector<Files::FileInfo> ViewMenu::getCurPageInfo(int pageNum){
        std::vector<Files::FileInfo> infos;
        for (int i = 0; i < ports_.size(); ++i){
            infos.push_back(ports_[i].getFileInfo());
        }
        return infos;
    }

    void ViewMenu::clearCurPageTexture(){
        for (auto& v : ports_){
            v.destroyTexture();
        }
    }
}
