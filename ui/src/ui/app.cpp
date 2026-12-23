#include "ui/app.h"
#include <atomic>
#include <mutex>

namespace UI{
    void Application::run(){
        while (ctx.isRunning()) {
            while (ctx.getMessage()){
                ctx.handleMesage();
                for (auto& w : widgets_){
                    w->handleEvent();
                }
            }

            if (ctx.windowIsMinimized()){
                SDLGuard::sleep(16);
                continue;
            }

            for (auto& cf : funcs_){
                cf.second(cf.first);
            }
            ctx.clearBackground(backgroundColor_);

            for (auto& w : widgets_){
                w->draw();
            }
            
            ctx.present();
            SDLGuard::sleep(16);
        }
    }

    void Application::appendWidgets(Widget *widget){
        widgets_.push_back(widget);
    }

    void Application::appendFunctions(void *data, Func f){
        funcs_.push_back(std::pair(data, std::move(f)));
    }
}
