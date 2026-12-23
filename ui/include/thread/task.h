#include <mutex>
#include <cstdint>
#include <vector>
#include <queue>
#include <thread>
#include <functional>
#include <condition_variable>
#include <utility>

class ThreadPool{
    using Task = std::function<void(void *)>;
    using TaskEntry = std::pair<Task, void*>;
    public:
        explicit ThreadPool(int threadNums){
            isRunning = true;
            for (int i = 0; i < threadNums; i++){
                works_.emplace_back([this] { taskLoop(); });
            }
        }

        ~ThreadPool(){
            stop();
        }

        void submitTask(void *argv, std::function<void(void *)> func){
            {
                std::unique_lock<std::mutex> lock(mut_);
                tasks_.push({std::move(func), argv});
            }
            cv_.notify_one();
        }
    
    private:
        void taskLoop(){
            while (true){
                // 获取函数指针以及参数
                TaskEntry task;
                {
                    std::unique_lock<std::mutex> lock(mut_);
                    cv_.wait(lock, [this]{
                        return !isRunning || !tasks_.empty();
                    });
                    if (!isRunning && tasks_.empty()){
                        break;
                    }
                    task = std::move(tasks_.front());
                    tasks_.pop();
                }

                try{
                    task.first(task.second);
                } catch(const std::exception& e){

                }
            }
        }

        void stop(){
            {
                std::unique_lock<std::mutex> lock(mut_);
                if (!isRunning){
                    return;
                }
                isRunning = false;
            }

            cv_.notify_all();
            for (auto& t : works_){
                if (t.joinable()){
                    t.join();
                }
            }
        }

    private:
        std::mutex mut_;
        std::vector<std::thread> works_;
        std::queue<TaskEntry> tasks_;
        std::condition_variable cv_;
        bool isRunning = false;
};
