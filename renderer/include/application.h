#pragma once
#include <string>
#include "screen.h"

namespace Render{
    class Application{
        public:
            static void run1(const std::string& file, int type,
            const std::string& execPath, std::atomic<uint32_t>& state, const ScreenInfo& info);
    };
}