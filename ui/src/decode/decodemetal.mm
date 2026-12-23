#include "decode/decodemetal.h"
#import <Foundation/Foundation.h>
#import <AVFoundation/AVFoundation.h>
#import <CoreVideo/CoreVideo.h>
#include <thread>

namespace Decode{
    bool DecodeMetal::decode(const std::string& path){
        @autoreleasepool{
            NSError* error = nil;
            // AVAssetReader 到达 Completed 后不能再次 startReading；
            // 循环播放时必须为每一轮重新创建 reader/output。
            NSURL* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path.c_str()]];
            AVAsset *asset = [AVAsset assetWithURL:url];
            AVAssetReader* reader = [[AVAssetReader alloc] initWithAsset:asset error:&error];

            if (!reader || error) {
                printf("reader error! \n");
                [reader cancelReading];
                [reader release];
                reader = nil;
                return false;
            }

            AVAssetTrack* videoTrack = nil;
            for (AVAssetTrack* track in [asset tracksWithMediaType:AVMediaTypeVideo]) {
                videoTrack = track;
                break;
            }
            if (!videoTrack) {
                printf("videoTrack error \n");
                [reader cancelReading];
                [reader release];
                return false;
            }

            NSDictionary* settings = @{
                (id)kCVPixelBufferPixelFormatTypeKey : @(kCVPixelFormatType_32BGRA),
                (id)kCVPixelBufferMetalCompatibilityKey : @YES,
                (id)kCVPixelBufferIOSurfacePropertiesKey : @{}, // 零拷贝必要
                (id)kCVPixelBufferWidthKey  : @960,
                (id)kCVPixelBufferHeightKey : @540,
            };

            AVAssetReaderTrackOutput* output = [AVAssetReaderTrackOutput assetReaderTrackOutputWithTrack:videoTrack
                                                                outputSettings:settings];
            [reader addOutput:output];

            if (![reader startReading]) {
                NSString *err = reader.error ? reader.error.localizedDescription : @"startReading failed";
                printf("startReading error: %s\n", [err UTF8String]);
                return false;
            }

            uint32_t frameCount = 0;

            while (reader.status == AVAssetReaderStatusReading && !needStop_.load()
                            && frameCount < viewMaxDecodeFrameNums){
                CMSampleBufferRef sample = [output copyNextSampleBuffer];
                if (!sample) break;

                // 为防止实时渲染过快，这里获取播放速度
                CMTime pts = CMSampleBufferGetPresentationTimeStamp(sample);
                double ptsSeconds = CMTimeGetSeconds(pts);

                CVPixelBufferRef pixel = CMSampleBufferGetImageBuffer(sample);
                if (pixel) {
                    CVPixelBufferRetain(pixel);

                    bool startsNewTimeline = nextStartsNewTimeline_.exchange(false);
                    insertFrameToSolt(pixel, ptsSeconds, startsNewTimeline);
                }

                frameCount++;
                CFRelease(sample);
            }

            if (reader.status == AVAssetReaderStatusFailed) {
                NSString *err = reader.error ? reader.error.localizedDescription : @"reading failed";
                printf("reader failed: %s\n", [err UTF8String]);
                return false;
            }

            [reader cancelReading];
            [reader release];
            return true;
        } 
    }

    // Metal 渲染器直接从 CVPixelBuffer 的 IOSurface 创建纹理。
    SDL_Texture *DecodeMetal::mapSDLTexture(void *pixelBuffer, SDL_Renderer *renderer){
        if (!pixelBuffer){
            printf("pixelBuffer is null\n");
            return nullptr;
        }
        SDL_PropertiesID props = SDL_CreateProperties();

        CVPixelBufferRef cvPixelBuffer = (CVPixelBufferRef)pixelBuffer;
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_FORMAT_NUMBER,
                      SDL_PIXELFORMAT_BGRA32);
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_WIDTH_NUMBER,
                      (int)CVPixelBufferGetWidth(cvPixelBuffer));
        SDL_SetNumberProperty(props, SDL_PROP_TEXTURE_CREATE_HEIGHT_NUMBER,
                      (int)CVPixelBufferGetHeight(cvPixelBuffer));

        if (!SDL_SetPointerProperty(props, SDL_PROP_TEXTURE_CREATE_METAL_PIXELBUFFER_POINTER, cvPixelBuffer)) {
            printf("set Metal pixel buffer error: %s\n", SDL_GetError());
            SDL_DestroyProperties(props);
            return nullptr;
        }
        SDL_Texture *tex = SDL_CreateTextureWithProperties(renderer, props);
        SDL_DestroyProperties(props);
        if (!tex) {
            printf("mapSDLTexture error: %s\n", SDL_GetError());
            return nullptr;
        }

        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_NONE);
        /* 
        CVPixelBufferLockBaseAddress(cvPixelBuffer, kCVPixelBufferLock_ReadOnly);
        const bool updated = SDL_UpdateTexture(tex, nullptr,
            CVPixelBufferGetBaseAddress(cvPixelBuffer),
            CVPixelBufferGetBytesPerRow(cvPixelBuffer));
        CVPixelBufferUnlockBaseAddress(cvPixelBuffer, kCVPixelBufferLock_ReadOnly);
        if (!updated) {
            printf("SDL_UpdateTexture error: %s\n", SDL_GetError());
            SDL_DestroyTexture(tex);
            return nullptr;
        }
        */

        return tex;
    }

    void DecodeMetal::insertFrameToSolt(void *pixel, double pts, bool startsNewTimeline){
        if (!pixel) return;
        while (solt_.pushSolt(pixel, pts, startsNewTimeline) < 0 && !needStop_.load()){
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    }

    VideoFrame DecodeMetal::takeFrameFromSlot(){
        return solt_.popSolt();
    }

    void DecodeMetal::releaseCVPixelBuffer(void *pixelBuffer){
        if (!pixelBuffer) return;
        CVPixelBufferRef buffer = (__bridge CVPixelBufferRef)pixelBuffer;
        CVPixelBufferRelease(buffer);
    }

    void DecodeMetal::stopDecoder(){
        needStop_.store(true);
        while (isRunning_.load()){
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }

        while (true){
            Decode::VideoFrame frame = solt_.popSolt();
            if (!frame.pixel){
                break;
            }
            releaseCVPixelBuffer(frame.pixel);
        }
        isRunning_.store(false);
        nextStartsNewTimeline_.store(false);
    }

    void DecodeMetal::runningLoop(const std::string path){
        isRunning_.store(true);
        needStop_.store(false);
        while (!needStop_.load()){
            if (decode(path)){
                nextStartsNewTimeline_.store(true);
                continue;
            }
            break;
        }
        isRunning_.store(false);
    }
}
