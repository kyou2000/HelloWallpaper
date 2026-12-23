#include "screen.h"
#import <AppKit/NSScreen.h>

void GetScreenInfos(ScreenInfo *screenInfos, int *nums){
    NSArray<NSScreen *> *screens = [NSScreen screens];
    int count = (int)screens.count;
    if (!screenInfos){
        *nums = count;
        return;
    }

    int i = 0;
    for (NSScreen *screen in [NSScreen screens]){
        NSDictionary *desc = [screen deviceDescription];
        CGFloat scale = screen.backingScaleFactor;
        // MacOS直接获取到的是逻辑大小，需要乘scale计算物理大小
        screenInfos[i].physicalWidth = (float)(screen.frame.size.width * scale);
        screenInfos[i].physicalHeight = (float)(screen.frame.size.height * scale);
        screenInfos[i].logicalWidth = (float)screen.frame.size.width;
        screenInfos[i].logicalHeight = (float)screen.frame.size.height;
        screenInfos[i].scaleFactor = (float)scale;
        screenInfos[i].displayID = [screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
        screenInfos[i].isMainWindow = (screen == [NSScreen mainScreen]);
        i++;
    }
}

ScreenInfo getMainScreenInfo(){
    NSScreen *screen = [NSScreen mainScreen];
    CGFloat scale = screen.backingScaleFactor;
    ScreenInfo info{};
    info.physicalWidth = (float)(screen.frame.size.width * scale);
    info.physicalHeight = (float)(screen.frame.size.height * scale);
    info.logicalWidth = (float)screen.frame.size.width;
    info.logicalHeight = (float)screen.frame.size.height;
    info.scaleFactor = (float)scale;
    info.displayID = [screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
    info.isMainWindow = true;
    return info;
}
