#include "utils/file.h"

namespace Files{
    void SDLCALL HandleSelectedFile(void* userData, const char* const* fileList, int){
        auto* selection = static_cast<FileSelectionState*>(userData);
        if (!fileList || !fileList[0]){
            return;
        }

        std::lock_guard<std::mutex> lock(selection->fileMtx);
        selection->selectedFile = std::move(fileList[0]);
        selection->requested = true;
    }

    std::vector<FileInfo> AllFiles::loadAllFile(){
        std::vector<FileInfo> fileInfo;
        sqlite3_stmt *stmt = nullptr;
        // 查询所有的数据
        const char *sql = "SELECT path, type FROM config;";
        int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
        if (rc != SQLITE_OK){
            fprintf(stderr, "prepare 失败: %s\n", sqlite3_errmsg(db));
            return fileInfo;
        }
        
        while ((rc = sqlite3_step(stmt)) == SQLITE_ROW){
            const unsigned char *path = sqlite3_column_text(stmt, 0);
            std::string str = path ? reinterpret_cast<const char *>(path) : "";
            const int type = sqlite3_column_int(stmt, 1);
            fileInfo.push_back(std::move(FileInfo{ str, type }));
        }

        if (rc != SQLITE_DONE) {
            fprintf(stderr, "step 出错: %s\n", sqlite3_errmsg(db));
        }

        sqlite3_finalize(stmt);
        return fileInfo;
    }

    bool AllFiles::insert(const FileInfo& info){
        sqlite3_stmt *stmt = NULL;
        const char *sql = "INSERT INTO config (path, type) VALUES (?, ?);";
        int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
        if (rc != SQLITE_OK) {
            fprintf(stderr, "prepare 失败: %s\n", sqlite3_errmsg(db));
            throw std::runtime_error("prepare error");
        }

        sqlite3_bind_text(stmt, 1, info.filePath.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, info.type);

        bool isExesit = false;
        rc = sqlite3_step(stmt);
        if (rc == SQLITE_DONE){

        } else if (rc == SQLITE_CONSTRAINT){
            isExesit = true;
        } else {
            fprintf(stderr, "插入失败: %s\n", sqlite3_errmsg(db));
            sqlite3_finalize(stmt);
            throw std::runtime_error("insert error");
        }

        sqlite3_finalize(stmt);
        return !isExesit;
    }

    bool AllFiles::delate(const std::string& path){
        sqlite3_stmt *stmt = NULL;
        const char *sql = "DELETE FROM config WHERE path = ?;";

        int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
        if (rc != SQLITE_OK){
            fprintf(stderr, "prepare 失败: %s\n", sqlite3_errmsg(db));
            return false;
        }

        sqlite3_bind_text(stmt, 1, path.c_str(), -1, SQLITE_TRANSIENT);
        
        rc = sqlite3_step(stmt);
        if (rc != SQLITE_DONE){
            fprintf(stderr, "删除失败: %s\n", sqlite3_errmsg(db));
            sqlite3_finalize(stmt);
            return false;
        }

        int changed = sqlite3_changes(db);
        sqlite3_finalize(stmt);

        if (changed == 0){
            printf("db no change\n");
        }
        return true;
    }
}