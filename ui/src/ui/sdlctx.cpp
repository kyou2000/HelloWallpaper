#include "ui/sdlctx.h"
#include "utils/check.h"

namespace UI{
    void SDLGuard::handleMesage(){
        if (event_.type == SDL_EVENT_QUIT){
            running_ = false;
        } else if (event_.type == SDL_EVENT_WINDOW_MINIMIZED){
            isMinimized_ = true;
        } else if (event_.type == SDL_EVENT_WINDOW_RESIZED){
            isResize_ = true;
        } else if (event_.type == SDL_EVENT_WINDOW_RESTORED){
            // 监听窗口最小化还原
            isMinimized_ = false;
            isRestored_ = true;
        }
    }

    void SDLGuard::init(const Extent& ext, const std::string& name){
#ifndef MacOSX_
        // 检查是否支持GPU渲染
        bool available = gpuIsAvailable();
        if (!available){
            throw std::runtime_error("not support GPU");
        }

        SDL_GPUShaderFormat shaderFormat;
#endif
        SDL_WindowFlags flags;

#ifdef MacOSX_
        flags = SDL_WINDOW_METAL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_BORDERLESS |
                                SDL_WINDOW_HIGH_PIXEL_DENSITY;
#endif

#ifdef WIN32_
        flags = SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_BORDERLESS;
        shaderFormat = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL;

#endif
        window_ = SDL_CreateWindow(
        name.c_str(),
        ext.width,
        ext.height,
        flags
        );

        if (!window_) {
            throw std::runtime_error("create window error");
        }

#ifdef MacOSX_
        renderer_ = SDL_CreateRenderer(window_, "metal");
#else
        device_ = SDL_CreateGPUDevice(
        shaderFormat,
        true,  // 开发阶段开启调试/验证
        NULL   // 不指定后端，由 SDL 自动选择
        );

        if (!device_){
            throw std::runtime_error("create device error");
        }

        renderer_ = SDL_CreateGPURenderer(device_, window_);
#endif

        if (!renderer_){
            throw std::runtime_error(std::string("create render error: ") + SDL_GetError());
        }

        running_ = true;
        
    }

    void SDLGuard::destroy(){
        if (renderer_){
            SDL_DestroyRenderer(renderer_);
            renderer_ = nullptr;
        }

        if (device_){
            SDL_DestroyGPUDevice(device_);
            device_ = nullptr;
        }
        
        if (window_){
            SDL_DestroyWindow(window_);
            window_ = nullptr;
        }
    }        
}
