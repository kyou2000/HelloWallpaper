#pragma once
#include <SDL3/SDL.h>
#include <cstdint>
#include <queue>
#include <stdexcept>
#include <string>
#include <functional>
#include "file.h"
#include "decode/decodecpu.h"
#include "check.h"
#include <mach-o/dyld.h>
#include <limits.h>
#include <libgen.h>

namespace UI{
    struct Extent{
        float width;
        float height;
    };

    struct SDLHitMessage{
        SDL_FRect para; // dock栏本身
        std::vector<SDL_FRect> widgetsRect; // dock栏内的其他控件
    };

    struct ViewInfoPage{
        std::string curName;
        std::string path;
        int type;
        int tag; // 当UI中有控件被点击了置该标志为true
    };

    struct Image{
        public:
            Image(){
                hight = 0;
                width = 0;
                channels = 0;
                data = nullptr;
            }

            ~Image() = default;
            
            unsigned char *data;
            int32_t width;
            int32_t hight;
            int32_t channels;

            size_t getDataSize(){
                return width * hight * channels;
            }

            int loadImage(const std::string& path);

            void freeData();
    };

    struct ViewMessage{
        std::vector<Decode::FrameData> frameDatas; // 只展示一页，最大为9
        std::vector<Files::FileInfo> fileInfos; // 保存来自数据库的所有信息
        std::atomic<int> count{0};
        std::queue<int> indexer;
        int page;

        // move语义
        void postOne(const Files::FileInfo& info){
            fileInfos.push_back(std::move(info));
            frameDatas.push_back(std::move(Decode::FrameData{}));
        }

        // move语义，这个只在刚从数据库加载数据的时候使用
        void postMulti(const std::vector<Files::FileInfo>& infos){
            const int size = infos.size();
            const int messageSize = std::min(9, size);
            frameDatas.resize(messageSize);
            fileInfos = std::move(infos);
        }

        // 清理
        void clearFrameData();

        void clean(){
            clearFrameData();
            fileInfos.clear();
        }
    };

    // 设置SDL回调函数，该范围用于鼠标可拖拽窗口
    SDL_HitTestResult WindowHitTest(SDL_Window* window,
                                const SDL_Point* point,
                                void* userData);

    // 检查鼠标是否在一个固定的区域内
    static inline bool contains(SDL_FRect rect, SDL_FPoint point){
        bool isContains_ = point.x >= rect.x && point.x <= rect.x + rect.w &&
                            point.y >= rect.y && point.y <= rect.y + rect.h;
        return isContains_;
    }

    // 传入父容器的rect，以及子容器的缩放比例，返回窗口中真实的rect
    static SDL_FRect getRealRect(const SDL_FRect& para, const SDL_FRect& ratio){
        return { para.x + ratio.x * para.w,
                para.y + ratio.y * para.h,
                ratio.w * para.w,
                ratio.h * para.h
            };
    }

    // 应对GPU渲染的缩放问题
    static inline SDL_FRect getScaleRect(const SDL_FRect& rect, const float scale){
        return {
            rect.x * scale, rect.y * scale, rect.w * scale, rect.h * scale,
        };
    }

    // 弹窗
    static inline void DrawMessageWindow(SDL_Window* window, const std::string& msg){
        SDL_ShowSimpleMessageBox(
            SDL_MESSAGEBOX_INFORMATION,
            "提示",
            msg.c_str(),
            window
        );
    }

    static inline std::string getRealExecPath(){
        char buffer[PATH_MAX];
        uint32_t pathSize = sizeof(buffer);
        if (_NSGetExecutablePath(buffer, &pathSize) != 0) return ".";
        char resolved[PATH_MAX];
        if (!realpath(buffer, resolved)) return ".";

        std::filesystem::path p = std::filesystem::canonical(buffer);
        return p.parent_path();
    }
}
