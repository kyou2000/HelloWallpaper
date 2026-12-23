#pragma once
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "utils/utils.h"

namespace UI{
    // 封装SDL资源
    class SDLGuard{
        public:
            explicit SDLGuard(const Extent& ext, const std::string& name){
                SDL_Init(SDL_INIT_VIDEO);
                init(ext, name);
            }

            explicit SDLGuard(const Extent& ext, const std::string& name, float scale){
                SDL_Init(SDL_INIT_VIDEO);
                init(ext, name);
                scale_ = scale;
            }

            ~SDLGuard(){
                destroy();
                SDL_Quit();
            }

            SDLGuard(const SDLGuard&) = delete;
            SDLGuard& operator=(const SDLGuard&) = delete;

            bool getMessage(){
                return SDL_PollEvent(&event_);
            }

            bool isRunning() const{
                return running_;
            }

            void handleMesage();

            bool windowIsMinimized() const {
                return isMinimized_;
            }

            SDL_Renderer *render(){
                return renderer_;
            }

            // 这个函数会覆盖整个背景，需要在其他控件之前绘制
            void clearBackground(const SDL_Color& color){
                SDL_SetRenderDrawColor(renderer_, color.r, color.g, color.b, color.a);
                SDL_RenderClear(renderer_);
            }

            // 呈现
            void present(){
                SDL_RenderPresent(renderer_);
            }

            // 单位 ：ms
            static void sleep(uint32_t times){
                SDL_Delay(times);
            }

            float scale() const {
                return scale_;
            }

            void setCloseState(){
                running_ = false;
            }

            // 最小化窗口
            void setWindowMinimized(){
                SDL_MinimizeWindow(window_);
                isMinimized_ = true;
                SDL_SyncWindow(window_);
            }

            // 返回鼠标坐标是否在指定区域内
            bool isContains(const SDL_FRect& rect){
                const float x = event_.button.x;
                const float y = event_.button.y;
                bool isContains_ = x >= rect.x && x <= rect.x + rect.w &&
                            y >= rect.y && y <= rect.y + rect.h;
                return isContains_;
            }

            // 鼠标左键是否点击
            bool isLeftMouseClick(){
                return event_.type == SDL_EVENT_MOUSE_BUTTON_UP && 
                    event_.button.button == SDL_BUTTON_LEFT;
            }

            // 鼠标右键点击
            bool isRightMouseClick(){
                return event_.type == SDL_EVENT_MOUSE_BUTTON_UP && 
                        event_.button.button == SDL_BUTTON_RIGHT;
            }

            // 设置hit回调函数
            void setSDLHitCallback(const SDLHitMessage& msg){
                SDL_SetWindowHitTest(window_, WindowHitTest, (void *)&msg);
            }

            // 获取window句柄
            SDL_Window *window(){
                return window_;
            }

            // 获取鼠标光标坐标
            SDL_FPoint getMousePoint(){
                return SDL_FPoint{ event_.button.x, event_.button.y };
            }

            void resetIsRestored(){
                isRestored_ = false;
            }

            bool const isRestored() const{
                return isRestored_;
            }
        
        private:
            void init(const Extent& ext, const std::string& name);

            void destroy();

        private:
            SDL_Window *window_ = nullptr;
            SDL_Renderer *renderer_ = nullptr;
            SDL_GPUDevice *device_ = nullptr;
            SDL_Event event_;
            bool running_ = false;
            bool isMinimized_ = false;
            bool isResize_ = false;
            bool isRestored_ = false;
            float scale_ = 1.0f; // 目前发现在metal上渲染的时候需要按照物理像素大小渲染
    };

    // 封装SDL_ttf
    class SDLTtfGuard{
        public:
            explicit SDLTtfGuard(SDLGuard& ctx) : ctx_(ctx){
                TTF_Init();
            }

            ~SDLTtfGuard(){
                destroy();
                TTF_Quit();
            }

            SDLTtfGuard(const SDLTtfGuard&) = delete;
            SDLTtfGuard& operator=(const SDLTtfGuard&) = delete;

            void loadFontTTC(const std::string& fontPath, int index){
                SDL_PropertiesID props = SDL_CreateProperties();
                if (props == 0) {
                    throw std::runtime_error("create props error");
                }

                SDL_SetStringProperty(props, TTF_PROP_FONT_CREATE_FILENAME_STRING, 
                    fontPath.c_str());

                SDL_SetFloatProperty(props, TTF_PROP_FONT_CREATE_SIZE_FLOAT, 32.0f);

                SDL_SetNumberProperty(props, TTF_PROP_FONT_CREATE_FACE_NUMBER, index);

                font_ = TTF_OpenFontWithProperties(props);
                if (!font_) {
                    SDL_Log("字体加载失败: %s", SDL_GetError());
                    SDL_DestroyProperties(props);
                    throw std::runtime_error("create font error");
                }
                SDL_DestroyProperties(props);
            }

            // 这个函数返回的SDLTexture需要自行释放
            std::pair<SDL_Texture *, Extent> getSDLTexture(const std::string& str,
                                            const SDL_Color& color){
                // 这里使用 Blended 模式获得抗锯齿效果
                SDL_Surface *surface = TTF_RenderText_Blended(font_, str.c_str(), 0, color);
                if (!surface) {
                    SDL_Log("文字渲染失败: %s", SDL_GetError());
                    throw std::runtime_error("create surface error");
                }

                Extent ext = { static_cast<float>(surface->w), static_cast<float>(surface->h) };

                // 3. 转换为纹理
                SDL_Texture *texture = SDL_CreateTextureFromSurface(ctx_.render(), surface);
                SDL_DestroySurface(surface); // 纹理创建后即可释放 Surface
                return std::pair(texture, ext);
            }

            // 动态调整文字渲染大小，默认32
            void setTextSize(float textSize){
                if (!TTF_SetFontSize(font_, textSize)){
                    throw std::runtime_error("set text size error");
                }
            }

            void drawText(SDL_Texture *texture, const SDL_FRect& rect){
                SDL_RenderTexture(ctx_.render(), texture, NULL, &rect);
            }

        private:
            void destroy(){
                if (font_){
                    TTF_CloseFont(font_);
                    font_ = nullptr;
                }
            }

        private:
            SDLGuard& ctx_;
            TTF_Font *font_ = nullptr;
    };
}