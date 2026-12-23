#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <cstdlib>

typedef uint8_t* framePtr; 

namespace Decode{
    struct FrameData{
        int width = 0;
        int height = 0;
        framePtr data = nullptr;
        size_t dataSize;
        bool isAlloc = false;

        FrameData() = default;
        ~FrameData() = default;

        FrameData(const FrameData&) = delete;
        FrameData& operator=(const FrameData&) = delete;

        FrameData(FrameData&& other) noexcept{
            swap(other);
        }

        FrameData& operator=(FrameData&& other) noexcept{
            if (this != &other){
                swap(other);
            }
            return *this;
        }

        void alloc(size_t size){
            isAlloc = true;
            data = (framePtr)malloc(size);
            if (!data){
                isAlloc = false;
            }
        }

        bool freeFrame(){
            if (isAlloc){
               free(data);
               data = nullptr;
               isAlloc = false;
               return true;
            }
            return false;
        }

    private:
        void swap(FrameData& other){
            std::swap(width, other.width);
            std::swap(height, other.height);
            std::swap(data, other.data);
            std::swap(isAlloc, other.isAlloc);
            std::swap(dataSize, other.dataSize);
        }
    };

    class VideoDecoder{
        public:
           VideoDecoder() = default;
           ~VideoDecoder(){

           }

           void decodeOnce(const std::string& videoPath, FrameData& frameData);
    };

}
