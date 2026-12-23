#pragma once
#include <string>
#include <vector>
#include <SDL3/SDL.h>
#include <filesystem>
#include "sqlite3/sqlite3.h"
#include "wallpapertype/wallpapertype.h"


namespace Files{
    constexpr size_t maxFilePathLen = 4096;

    struct FileInfo{
        std::string filePath;
        int type;
    };

    // 文件选择窗口
    struct FileSelectionState {
        bool requested = false;
        std::string selectedFile;
        std::mutex fileMtx;
    };

    // 文件选择窗口回调函数
    void SDLCALL HandleSelectedFile(void* userData, const char* const* fileList, int);

    // 加载和写入当前所有壁纸文件，路径采用数据库保存
    class AllFiles{
        static constexpr const char *dbName = "wallpaper.db";
        public: 
            AllFiles(){
                int rc = sqlite3_open(dbName, &db);
                if (rc != SQLITE_OK){
                    fprintf(stderr, "无法打开数据库: %s\n", sqlite3_errmsg(db));
                    throw std::runtime_error("can not open db");
                }

                const char *sql = "CREATE TABLE IF NOT EXISTS config (path VARCHAR(4096) PRIMARY KEY, type INTEGER);";
                rc = sqlite3_exec(db, sql, nullptr, nullptr, &err_msg);
                if (rc != SQLITE_OK){
                    fprintf(stderr, "SQL 错误: %s\n", err_msg);
                    sqlite3_free(err_msg);
                    throw std::runtime_error("create table error");
                }
            }

            ~AllFiles(){
                if (db){
                    sqlite3_close(db);
                    db = nullptr;
                }
            };

            // 从数据库中加载当前保存的壁纸信息
            std::vector<FileInfo> loadAllFile();
            
            // 增加新的壁纸，返回值用于判断是否已经存在
            bool insert(const FileInfo& info);

            // 删除指定的壁纸
            bool delate(const std::string& path);

        private:
            sqlite3 *db = nullptr;
            char *err_msg = nullptr;
    };

    // 下面的两种函数都是直接从路径中直接截取的
    // 判断当前的壁纸的类型
    static inline int getWallpaperType(const std::string& path){
        std::filesystem::path p(path);
        std::string ext = p.extension().string();
        if (ext == ".jpeg" || ext == ".jpg" || ext == ".png"){
            return WALLPAPER_STATIC;
        } else if (ext == ".mp4"){
            return WALLPAPER_DYNAMIC;
        } else {
            return TYPE_ERROR;
        }
    }

    // 获取壁纸名称
    static inline std::string getWallpaperName(const std::string& path){
        std::filesystem::path p(path);
        return p.stem().string();
    }
}
