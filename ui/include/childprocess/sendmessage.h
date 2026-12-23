#pragma once 
#include "childprocess.h"
#include "code.h"

namespace UI{
    static bool sendRunningMessage(ChildProcess& ch){
        uint32_t code = EXEC_WALLPAPER_RUNNING;
        if (ch.sendMsg(&code, 4) != 4){
            return false;
        }
        return true;
    }

    static bool sendExitMesage(ChildProcess& ch){
        uint32_t code = EXEC_EXIT_WALLPAPER;
        if (ch.sendMsg(&code, sizeof(uint32_t)) != 4){
            return false;
        }
        return true;
    }

    static bool sendStopMessage(ChildProcess& ch){
        uint32_t code = EXEC_STOP_WALLPAPER;
        if (ch.sendMsg(&code, sizeof(uint32_t)) != 4){
            return false;
        }
        return true;
    }

    static bool sendSwitchMessage(ChildProcess& ch, int type, 
                        const std::string& file){
        size_t size = 9 + file.length();
        std::vector<uint8_t> data(size);
        uint32_t strLen = file.length();
        uint32_t code;
        if (type == WALLPAPER_STATIC){
            code = EXEX_SWITCH_WALLPAPER_STATIC;
        } else if(type == WALLPAPER_DYNAMIC){
            code = EXEX_SWITCH_WALLPAPER_DYNAMIC;
        }
        memcpy(data.data(), &code, 4);
        memcpy(data.data() + 4, &strLen, 4);
        memcpy(data.data() + 8, file.c_str(), file.length() + 1);
        if (ch.sendMsg(data.data(), size) != size){
            return false;
        }   
        return true;
    }

    static bool sendContextMessage(ChildProcess& ch, const ScreenInfo& info){
        uint32_t payloadSize = sizeof(ScreenInfo);
        size_t dataSize = 8 + payloadSize;
        uint32_t code = EXEC_RECEIVE_CONTEXT;
        std::vector<uint8_t> data(dataSize);
        
        memcpy(data.data(), &code, 4);
        memcpy(data.data() + 4, &payloadSize, 4);
        memcpy(data.data() + 8, &info, payloadSize);
        
        if (ch.sendMsg(data.data(), dataSize) != dataSize){
            return false;
        }
        return true;
    }
}
