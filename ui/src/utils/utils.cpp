#include "utils/utils.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace UI{
    SDL_HitTestResult WindowHitTest(SDL_Window* window,
                                const SDL_Point* point,
                                void* userData){
        int width = 0;
        int height = 0;
        SDL_GetWindowSize(window, &width, &height);
        SDLHitMessage *msg = static_cast<SDLHitMessage *>(userData);

        const float x = static_cast<float>(point->x);
        const float y = static_cast<float>(point->y);
        const float windowWidth = static_cast<float>(width);
        const SDL_FPoint windowPoint{x, y};

        bool contains_ = false;
        for (const auto& rect_ : msg->widgetsRect){
            contains_ |= contains(rect_, windowPoint);
        }

        if (contains_){
            return SDL_HITTEST_NORMAL;
        }

        if (y < msg->para.h){
            return SDL_HITTEST_DRAGGABLE;
        }

        
        return SDL_HITTEST_NORMAL;
    }

    int Image::loadImage(const std::string& path){
        data = stbi_load(path.c_str(), &width, &hight, nullptr, STBI_rgb_alpha);
        if (!data){
            printf("can not load image !\n");
            return -1;
        }
        channels = 4;
        return 0;
    }

    void Image::freeData(){
        if (!data) return;
        stbi_image_free(data);
        data = nullptr;
    }

    void ViewMessage::clearFrameData(){
        for (auto& f : frameDatas){
            if (!f.freeFrame()){
                stbi_image_free(f.data);
            }
        }
        frameDatas.clear();
    }
}