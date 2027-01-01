#include <iostream>
#include "ui/app.h"
#include "utils/utils.h"
#include "wallpapertype/wallpapertype.h"
#include "screen.h"
#include "decode/decode.h"
#include "thread/task.h"
#include "childprocess/childprocess.h"
#include "childprocess/sendmessage.h"

using namespace UI;

#define VIEW_MENU 0
#define VIEW_PAGE 1

// 目前来看视觉效果比较好的就是比例就是0.606
// 后续以屏幕高为基准（横屏）
constexpr float hwRatio = 0.606f;
constexpr int kParentWatchFd = 11; // 起始fd编号

struct ScreenContext{
    ScreenInfo info;
    ChildProcess process;
};

int main(){
    std::string childPath = getRealExecPath() + "/wallpaperrender";
    
    // 获取主屏幕逻辑大小
    ScreenInfo info = getMainScreenInfo();
    const float height = info.logicalHeight * 0.7f;
    const float width = height / hwRatio;
    SDL_FRect extent = { 0, 0, width, height };

    int screenCount = 0;
    GetScreenInfos(nullptr, &screenCount);
    std::vector<ScreenInfo> screenInfos(screenCount);
    GetScreenInfos(screenInfos.data(), &screenCount);

    Files::AllFiles dataBase;
    std::vector<Files::FileInfo> fileInfos = dataBase.loadAllFile();

    Application app("hellowallpaper", { width, height }, info.scaleFactor);
    app.setBackGroundColor({ 38, 42, 52, 255 });
    SDLTtfGuard ttf(app.ctx);

    std::string ttcPath;
#ifdef MacOSX_
    ttcPath = "/System/Library/Fonts/Hiragino Sans GB.ttc";
#endif
    ttf.loadFontTTC(ttcPath, 0);

    ViewMessage message{};
    message.page = 0;
    ThreadPool pool(2);
    Decode::VideoDecoder video;
    std::string curFile;
    int curType;
    ViewInfoPage vip;
    vip.tag = false;
    int curWindow = VIEW_MENU;
    int screenIdx = 0;
    std::vector<ScreenContext> screenContexts(screenCount);
    
    for (int i = 0; i < screenCount; ++i){
        screenContexts[i].info = screenInfos[i];
        screenContexts[i].process.setParentWatchFd(kParentWatchFd + i);
    }

    // 刷新当前页
    auto asyncDecodeOnce = [&message, &video](void *){
        const int start = message.page * 9;
        const int end = std::min(static_cast<int>(message.fileInfos.size()), start + 9);
        int j = 0;
        for (int i = start; i < end; ++i){
            if (message.fileInfos[i].type == WALLPAPER_DYNAMIC){
                video.decodeOnce(message.fileInfos[i].filePath, message.frameDatas[j]);

            } else if (message.fileInfos[i].type == WALLPAPER_STATIC){
                Image image;
                image.loadImage(message.fileInfos[i].filePath);
                message.frameDatas[j].data = image.data;
                message.frameDatas[j].height = image.hight;
                message.frameDatas[j].width = image.width;
            }
            message.indexer.push(j);
            message.count++;
            j++;
        }
    };
    
    // dock栏
    SDL_FRect dockRect = getRealRect(extent, { 0.f, 0.f, 1.0f, 0.05f });
    Dock dock(app.ctx, ttf, dockRect);
    dock.setSDLHitCallback();
    dock.setCloseFunc(nullptr, [&screenContexts](void *){
        for (auto& sc : screenContexts){
            if (sc.process.isRunning()){
                sendExitMesage(sc.process);
            }
        }
    });
    app.appendWidgets(&dock);

    // 去除dock栏后的范围
    SDL_FRect lastRect = { extent.x, dockRect.h, extent.w, extent.h - dockRect.h };
    
    // 功能键区域
    SDL_FRect funcRect = { lastRect.x, lastRect.y, lastRect.w, lastRect.h * 0.08f };
    Files::FileSelectionState fileState;
    Button loadFileButton(app.ctx, ttf, getRealRect(funcRect, { 0.02, 0.05, 0.12, 0.7 }), "导入文件");
    loadFileButton.setOnClick(nullptr, [&](void *){
        // 打开文件目录
            SDL_DialogFileFilter filters[] = {
                {"Video", "mp4"},
                {"Image", "jpg;jpeg;png"},
            };
            SDL_ShowOpenFileDialog(Files::HandleSelectedFile, &fileState,
                                    app.ctx.window(), filters, 2, nullptr, false);
    });
    app.appendWidgets(&loadFileButton);

    // 展示栏范围
    SDL_FRect viewRect = getRealRect(lastRect, { 0.05f, 0.08f, 0.9f, 0.95f });
    SDL_FRect rightClickRect = getRealRect(viewRect, { 0, 0, 0.08, 0.05 });
    ViewMenu menu(app.ctx, ttf, viewRect, rightClickRect);
    RightClickMenu& rightClick = menu.getRightMenu();
    rightClick.setOnClick(nullptr, [&menu, &rightClick, &dataBase, &message, 
                &app, &ttf, &vip, &pool, &asyncDecodeOnce](void *){
        // 删除逻辑
        const int curPage = menu.curPage();
        const int curPageStartIndex = curPage * 9;
        const int hitIndex = menu.getHitIndex() + curPageStartIndex;
        const int nums = menu.getCurPageViewNums();
        ViewMenuPort& view = menu.getViewPort(hitIndex);
        const std::string removePath = view.getFileInfo().filePath;
        // 从数据库中删除数据
        dataBase.delate(removePath);

        // 从message队列的Frame中和Viewport队列中的数据
        message.fileInfos.erase(message.fileInfos.begin() + hitIndex);
        message.clearFrameData();
        menu.cleanViewPorts();

        // 如果删除后壁纸总数量小于maxPage的最小容量的话page也要减小
        if ((menu.maxPageNums() - 1) * 9 >= message.fileInfos.size()){
            menu.setMaxPageNums(menu.maxPageNums() - 1);
        }

        int page;
        int cruPageViewPortNums;
        if (message.fileInfos.size() < curPageStartIndex){
            page = curPage - 1;
            cruPageViewPortNums = 9;
            menu.setMaxPageNums(menu.maxPageNums() - 1);
        } else {
            page = curPage;
            cruPageViewPortNums = nums - 1;
        }

        menu.setCurPage(page);
        if (cruPageViewPortNums > 0){
            menu.createViewPortFromFileInfos(app.ctx, ttf, message.fileInfos, &vip);
            message.page = page;
            message.frameDatas.resize(menu.getCurPageViewNums());

            // 提交渲染解码命令
            pool.submitTask(nullptr, asyncDecodeOnce);
        }
        rightClick.setVisible(false);
    });
    menu.createViewPortFromFileInfos(app.ctx, ttf, fileInfos, &vip);
    int maxPageNums = std::max(ViewMenu::getPageNum(fileInfos.size()), 
                                    menu.maxPageNums());
    menu.setMaxPageNums(maxPageNums);
            
    app.appendWidgets(&menu);
    // 创建完视图后直接转移
    message.postMulti(fileInfos);
    pool.submitTask(nullptr, asyncDecodeOnce);

    // 检查解码完成的信号
    // 异步解码完成才能更新纹理
    app.appendFunctions(nullptr, [&message, &menu](void *){
        if (message.count.load() > 0){
            while (message.count.load() > 0){
                message.count--;
                int idx = message.indexer.front();
                // 更新纹理信息
                menu.getViewPort(idx).
                        updateTexture(message.frameDatas[idx]);
                message.indexer.pop();
            }
        }
    });

    // 处理壁纸展示页变化
    app.appendFunctions(nullptr, [&menu, &pool, &asyncDecodeOnce, &message, &app, &ttf, &vip](void *){
        if (menu.isPageChange()){
            menu.pageChangeReset();
            message.clearFrameData();
            int newPageNum = menu.curPage();
            message.page = newPageNum;
            // 触发展示页重渲染
            menu.cleanViewPorts();
            menu.createViewPortFromFileInfos(app.ctx, ttf, message.fileInfos, &vip);
            message.frameDatas.resize(menu.getCurPageViewNums());
            pool.submitTask(nullptr, asyncDecodeOnce);
        }
    });

    // 加载壁纸
    app.appendFunctions(nullptr, [&](void *){
        std::lock_guard<std::mutex> lock(fileState.fileMtx);
        if (fileState.requested){
            fileState.requested = false;
            const std::string name = fileState.selectedFile;
            int curPage = menu.curPage();
            int curPageViewPortNums = menu.getCurPageViewNums();

            // 先插入数据库检查是否存在，如果已经存在不会再向menu中插入了
            Files::FileInfo info = { name, Files::getWallpaperType(name) };
            if (dataBase.insert(info)){
                // 检查当前页是否满
                // 如果当前页已满的话只进行插入数据，不进行渲染
                message.fileInfos.push_back(info);
                if (curPageViewPortNums == 9){
                    // 这个只在当前页不是最后一页或最后一页已经满的时候
                    int maxPageNums = std::max(ViewMenu::getPageNum(message.fileInfos.size()), 
                                    menu.maxPageNums());
                    menu.setMaxPageNums(maxPageNums);

                } else {
                    menu.createViewPort(app.ctx, ttf, Files::getWallpaperName(name), &vip, info);
                    message.frameDatas.push_back(std::move(Decode::FrameData{}));
                    pool.submitTask(nullptr, asyncDecodeOnce);
                }
                
            } else {
                DrawMessageWindow(app.ctx.window(), "壁纸已存在");
            }
        }
    });

    // 创建新的一页
    // 点击单独的展示页进入详细加载页
    Decode::DecodeMetal viewVideoDecoder;
    Button returnButton(app.ctx, ttf, getRealRect(funcRect, { 0.02, 0.05, 0.12, 0.7 }), "返回");
    returnButton.setVisible(false);

    // 下拉菜单，用于选择屏幕
    DropdownMenu screenChooseMenu(app.ctx, getRealRect(viewRect, { 0.7, 0.5, 0.12, 0.04 }), ttf);
    screenChooseMenu.setTextSize(18)
                    .setChoseitemName("screen 1")
                    .setMenuVisible(false);

    std::string rootlabel = "screen ";
    for (int i = 0; i < screenCount; ++i){
        screenChooseMenu.addButton(rootlabel + std::to_string(i + 1));
    }
    app.appendWidgets(&screenChooseMenu);

    // 获取下拉菜单的点击项
    app.appendFunctions(nullptr, [&screenChooseMenu, &screenIdx](void *){
        if (screenChooseMenu.isMemuSelected()){
            int selectIdx = screenChooseMenu.getMenuHitIndex();
            screenIdx = selectIdx;
            screenChooseMenu.resetMenuHitState();
            screenChooseMenu.setChoseitemName("screen " + std::to_string(selectIdx + 1));
        }
    });

    SDL_FRect playerRect = getRealRect(viewRect, { 0.05, 0.2, 0.4, 0.4 });
    Player viewPlayer(app.ctx, playerRect, viewVideoDecoder);
    viewPlayer.setVisible(false);
    app.appendWidgets(&viewPlayer);

    // 在预览页显示相关信息
    Text nameKey(app.ctx, getRealRect(viewRect, { 0.55, 0.1, 0.2, 0.2 }), 
                ttf, "信息", { 255, 255, 255, 255 }, 34);

    nameKey.setVisible(false);
    app.appendWidgets(&nameKey);

    Text nameValue(app.ctx, ttf);
    nameValue.setVisible(false);
    nameValue.setRect(getRealRect(viewRect, { 0.55, 0.3, 0.3, 0.2 }));
    app.appendWidgets(&nameValue);

    // 设置壁纸按钮
    Button setWallpaperButton(app.ctx, ttf, getRealRect(viewRect, { 0.53, 0.5, 0.16, 0.06 }), "设置为壁纸");
    setWallpaperButton.setVisible(false);

    setWallpaperButton.setOnClick(nullptr, [&curFile, &curType, 
        &childPath, &app, &screenContexts, &screenIdx](void *){
        ScreenContext& context = screenContexts[screenIdx];
        if (context.process.pollExit(nullptr)){
            std::vector<std::string> args = 
            { curFile, std::to_string(curType) };
            if (context.process.lunch(childPath, args) == 0){
                if (!sendContextMessage(context.process, context.info)){
                    printf("send Context Error\n");
                }

                if (!sendRunningMessage(context.process)){
                    printf("send Running Error\n");
                }
            } else {
                DrawMessageWindow(app.ctx.window(), "壁纸启动失败");
            }
        } else {
            if (!sendSwitchMessage(context.process, curType, curFile)){
                DrawMessageWindow(app.ctx.window(), "设置壁纸失败");
            }
        }
    });
    app.appendWidgets(&setWallpaperButton);

    returnButton.setOnClick(nullptr, [&menu, &loadFileButton, &returnButton, &screenChooseMenu, 
        &viewPlayer, &nameKey, &nameValue, &setWallpaperButton, &curWindow](void *){
        menu.setVisible(true);
        loadFileButton.setVisible(true);
        returnButton.setVisible(false);
        viewPlayer.setVisible(false);
        nameKey.setVisible(false);
        nameValue.setVisible(false);
        setWallpaperButton.setVisible(false);
        screenChooseMenu.setVisible(false);
        viewPlayer.stop();
        curWindow = VIEW_MENU;
    });
    app.appendWidgets(&returnButton);

    // 跳转到详细的预览页
    app.appendFunctions(nullptr, [&vip, &menu, &loadFileButton, &returnButton, 
        &pool, &viewVideoDecoder, &viewPlayer, &nameKey, &nameValue, &screenChooseMenu,
        &setWallpaperButton, &curFile, &curType, &message, &curWindow](void *){
        if (vip.tag){
            vip.tag = false;
            curWindow = VIEW_PAGE;
            menu.setVisible(false);
            loadFileButton.setVisible(false);
            returnButton.setVisible(true);
            viewPlayer.setVisible(true);
            nameKey.setVisible(true);
            screenChooseMenu.setVisible(true);
            setWallpaperButton.setVisible(true);
            int hitIndex = ViewMenu::getIndexInPage(menu.getHitIndex());

            curFile = vip.path;
            curType = vip.type;

            viewPlayer.setType(curType);
            nameValue.reset(vip.curName, { 255, 255, 255, 255 }, 18);
            nameValue.setVisible(true);

            // 显示解码后的预览
            if (curType == WALLPAPER_STATIC){
                // 静态壁纸直接更新显示区域的图像
                viewPlayer.setTexture(message.frameDatas[hitIndex].data,
                                    message.frameDatas[hitIndex].width,
                                    message.frameDatas[hitIndex].height
                );

            } else if (curType == WALLPAPER_DYNAMIC){
                pool.submitTask(nullptr, [curFile, &viewVideoDecoder](void *){
                    viewVideoDecoder.runningLoop(curFile);
                });
            }
        }
    });

    // 最小化的时候保证后台不在进行解码
    dock.setMinimezedFunc(nullptr, [&viewPlayer, &curWindow](void *){
        if (curWindow == VIEW_PAGE)
                viewPlayer.miniStop();
    });

    // 窗口还原后还原解码
    app.appendFunctions(nullptr, [&curWindow, &app, &curFile, &curType, &viewVideoDecoder, &pool](void *){
        if (curWindow == VIEW_PAGE && app.ctx.isRestored() && curType == WALLPAPER_DYNAMIC){
            app.ctx.resetIsRestored();
            pool.submitTask(nullptr,[&viewVideoDecoder, &curFile](void *){
                viewVideoDecoder.runningLoop(curFile);
            });
        }
    });
    app.run();
    viewPlayer.stop(); // 为了安全考虑

    for (auto& context_ : screenContexts){
        if (context_.process.isRunning()){
            context_.process.stop(DEFAULT_WAIT_TIMES);
        }
    }

    message.clean();
    return 0;
}
