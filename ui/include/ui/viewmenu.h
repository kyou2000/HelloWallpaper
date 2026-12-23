#pragma once
#include "utils/utils.h"
#include "ui/widget.h"
#include "decode/decodecpu.h"
#include "wallpapertype/wallpapertype.h"
#include "rightclickmenu.h"
#include <utility>
#include <vector>

// 绘制当前在库壁纸的展示，动态壁纸只展示一帧
namespace UI{
    class ViewMenuPort : public Widget{
        public:
            explicit ViewMenuPort(SDLGuard& ctx, SDLTtfGuard& ttf, const SDL_FRect& rect, const std::string& label) :
                ctx_(ctx),
                Widget(ctx, rect), background_(ctx_, rect_, backgroundColor_),
                textRect_(ctx_, getRealRect(rect_, { 0.f, 0.8f, 1.f, 0.2f}), { 32, 32, 32, 100 }),
                text_(ctx_, getRealRect(textRect_.getRect(), { 0.02f, 0.1f, 1.f, 0.2f}), ttf, label, { 255, 255, 255, 255 }, 12)
                {}

            ViewMenuPort(const ViewMenuPort&) = delete;
            ViewMenuPort& operator=(const ViewMenuPort&) = delete;

            ViewMenuPort(ViewMenuPort&& other) noexcept :
                Widget(std::move(other)), ctx_(other.ctx_),
                backgroundColor_(other.backgroundColor_), background_(std::move(other.background_)),
                textRect_(std::move(other.textRect_)), info_(std::move(other.info_)),
                text_(std::move(other.text_)), texture_(std::exchange(other.texture_, nullptr)),
                hasTexture_(std::exchange(other.hasTexture_, false)), onMouse_(other.onMouse_),
                onClick_(std::move(other.onClick_)), data_(std::exchange(other.data_, nullptr)),
                page_(other.page_), index_(other.index_){
                isVisible_ = other.isVisible_;
            }
            ViewMenuPort& operator=(ViewMenuPort&&) noexcept = delete;

            ~ViewMenuPort(){
                if(texture_){
                    SDL_DestroyTexture(texture_);
                    texture_ = nullptr;
                    hasTexture_ = false;
                }
            }

            void setOnClick(void *data, std::function<void(void *)> func){
                data_ = data;
                onClick_ = std::move(func);
            }

            void handleEvent() override;

            void draw() override;

            void setPageNum(int i){
                page_ = i;
            }

            int getPageNum() const{
                return page_;
            }

            void setFileInfo(const Files::FileInfo& info){
                info_ = info;
            }

            void updateTexture(const Decode::FrameData& frameData);

            Files::FileInfo getFileInfo() const{
                return info_;
            }

            void destroyTexture(){
                if (hasTexture_ && texture_){
                    SDL_DestroyTexture(texture_);
                    texture_ = nullptr;
                    hasTexture_ = false;
                }
            }

            void setIndex(int idx){
                index_ = idx;
            }

            int getIndex() const{
                return index_;
            }

            SDL_FRect getRect() const{
                return rect_;
            }

            void setOnClickFuncState(bool b){
                onClickFuncState_ = b;
            }

        private:
            SDLGuard& ctx_;
            SDL_Color backgroundColor_{ 255, 255, 255, 255 }; // 暂时没有图像的时候默认用白色背景
            RectWidget background_;
            RectWidget textRect_;
            Files::FileInfo info_;
            Text text_;
            SDL_Texture *texture_ = nullptr;
            bool hasTexture_ = false;
            bool onMouse_ = false;
            bool onClickFuncState_ = true;
            std::function<void(void *)> onClick_;
            void *data_ = nullptr;
            int page_ = 0;
            int index_ = 0;
    };

    // 将一页中的多个ViewMenuPort放到一起
    class ViewMenu : public Widget{
        static constexpr int rowSize = 3;
        static constexpr int pageSize = 9;
        static constexpr float hViewRatio = 0.25f;
        static constexpr float hSpaceRatio = 0.05f;
        static constexpr float wViewRatio = 0.3f;
        static constexpr float wSpaceRatio = 0.033f; 

        public:
            ViewMenu(SDLGuard& ctx, SDLTtfGuard& ttf, SDL_FRect& rect, SDL_FRect& rightClickRect) : Widget(ctx, rect),
                rightClick_(ctx, rightClickRect, ttf),
                pre_(ctx, ttf, getRealRect(rect_, { 0.0, 0.9, 0.1, 0.05 }), "上一页"),
                next_(ctx, ttf, getRealRect(rect_, { 0.2, 0.9, 0.1, 0.05 }), "下一页"),
                pageNum_(ctx, getRealRect(rect_, { 0.13, 0.9, 0.1, 0.05 }), ttf, "1", { 255, 255, 255, 255 }, 16){
                    pre_.setButtonState(false);
                    next_.setButtonState(false);

                    rightClick_.setVisible(false);
                    
                    auto preFunc = [this](void *){
                        const int prePageNum = curPage_ - 1;
                        if (prePageNum == 0){
                            pre_.setButtonState(false);
                        }
                        clearCurPageTexture();
                        curPage_ = prePageNum;
                        next_.setButtonState(true);
                        isPageChange_ = true;
                        pageNum_.reset(std::to_string(curPage_ + 1), { 255, 255, 255, 255 }, 16);
                    };

                    auto nextFunc = [this](void *){
                        const int nextPageNum = curPage_ + 1;
                        if (nextPageNum + 1 >= maxPageNums_){
                            next_.setButtonState(false);
                        }
                        clearCurPageTexture();
                        curPage_ = nextPageNum;
                        pre_.setButtonState(true);
                        isPageChange_ = true;
                        pageNum_.reset(std::to_string(curPage_ + 1), { 255, 255, 255, 255 }, 16);
                    };

                    pre_.setOnClick(nullptr, preFunc);
                    next_.setOnClick(nullptr, nextFunc);
                }

            ~ViewMenu() = default;

            void handleEvent() override;

            void draw() override;

            static int getPageNum(int index){
                return index / pageSize + 1;
            }

            static int getIndexInPage(int index){
                return index % pageSize;
            }
 
            // 创建新的ViewPort，并且根据页数和
            int createViewPort(SDLGuard& ctx, SDLTtfGuard& ttf, 
                                const std::string& label, void *data, const Files::FileInfo& info);
                

            ViewMenuPort& getViewPort(int index){
                if (index >= ports_.size()){
                    throw std::runtime_error("index error, can not get view port");
                }
                return ports_[index];
            }

            void setCurPage(int i){
                curPage_ = i;
            }

            void createViewPortFromFileInfos(SDLGuard& ctx, SDLTtfGuard& ttf, 
                            const std::vector<Files::FileInfo> &infos, void *data);

            int getCurPageViewNums() const{
                return ports_.size();
            }

            // 返回当前页面状态是否改变
            // 注意：使用完后要进行重置
            bool isPageChange() const{
                return isPageChange_;
            }

            void pageChangeReset(){
                isPageChange_ = false;
            }

            std::vector<Files::FileInfo> getCurPageInfo(int pageNum);

            int curPage() const{
                return curPage_;
            }

            int getHitIndex() const{
                return hitIndex_;
            }

            RightClickMenu& getRightMenu(){
                return rightClick_;
            }

            void cleanViewPorts(){
                ports_.clear();
            }

            int maxPageNums() const{
                return maxPageNums_;
            }

            void setMaxPageNums(int num){
                maxPageNums_ = num;
                if (num > 1){
                    next_.setButtonState(true);
                }
            }

        private:
            // 清理当前页的纹理
            void clearCurPageTexture();

        private:
            RightClickMenu rightClick_;
            std::vector<ViewMenuPort> ports_;
            Button pre_; // 上一页
            Button next_; // 下一页
            Text pageNum_;
            int curPage_ = 0;
            int maxPageNums_ = 0;
            int hitIndex_ = 0;
            bool isPageChange_ = false;
    };
}
