#pragma once
#include <vector>
#include <functional>
#include "sdlctx.h"
#include "ui.h"

namespace UI{
    class Application{
        using Func = std::function<void(void *)>;
        using ControlFunc = std::pair<void *, Func>;

        public:
            explicit Application(const std::string& appName, const Extent& ext) :
                ctx(ext, appName){
                appName_ =  appName;             
            }

            explicit Application(const std::string& appName, const Extent& ext, float scale) :
                ctx(ext, appName, scale){
                appName_ =  appName;             
            }

            ~Application() = default;

            void run();
            void setBackGroundColor(SDL_Color backgroundColor){
                backgroundColor_ = backgroundColor;
            }

            void appendWidgets(Widget *widget);

            void appendFunctions(void *data, Func f);

        public:
            SDLGuard ctx;
        private:
            std::string appName_;
            SDL_Color backgroundColor_{};
            std::vector<Widget *> widgets_;
            std::vector<ControlFunc> funcs_;
    };
}