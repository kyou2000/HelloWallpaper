#include "backgroundrender.h"
#include "framesolt.h"
#include "videodecoder.h"
#include <thread>
#include <objc/runtime.h>
#include <Foundation/Foundation.hpp>
#include <Metal/Metal.hpp>
#include <CoreVideo/CVPixelBufferPool.h>
#include <QuartzCore/QuartzCore.hpp>
#include <simd/simd.h>
#include "utils.h"
using namespace MTL;

// 时间组件
struct Vertex{
    simd::float2 position; // 相对位置
    simd::float4 color;
};

struct PC{
    simd::float2 anchorPx;
    float scale;
};

namespace Render{
    int BackgroundRender::createDevice(){
        // 统一使用 metal-cpp 创建和持有设备对象。
        device = (void *)MTL::CreateSystemDefaultDevice();
        if (!device){
            printf("device is not support ! \n");
            return -1;
        }
        return 0;
    }

    int BackgroundRender::bindWindow(){
        if (!metalLayer){
            printf("MetalLayer error ! \n");
            return -1;
        }
        CA::MetalLayer* metalLayer_ = static_cast<CA::MetalLayer*>(metalLayer);
        // layer、CoreVideo 像素缓冲和 render pipeline 必须使用相同的像素格式。
        metalLayer_->setDevice(static_cast<Device *>(device));
        // CAMetalLayer 的 drawable 只支持 BGRA8Unorm，图片纹理单独转换为该顺序。
        const MTL::PixelFormat layerPixelFormat = MTL::PixelFormatBGRA8Unorm;
        metalLayer_->setPixelFormat(layerPixelFormat);
        // 设置飞行帧为3，这个性能是比较好的
        metalLayer_->setMaximumDrawableCount(backgroundMaximumDrawableCount);
        return 0;
    }

    int BackgroundRender::allocCommandQueue(){
        commandQueue = (void *)((Device *)device)->newCommandQueue();
        if (!commandQueue){
            printf("create commandQueue error ! \n");
            return -1;
        }
        return 0;
    }

    int BackgroundRender::buildShader(){
        std::string realPath = execPath + "../shader/background.metallib";
        NS::Error* pError = nullptr;
        Library* pLibrary = ((Device *)device)->newLibrary(NS::String::string(realPath.c_str(), NS::UTF8StringEncoding),
                                                                                &pError);

        if (!pLibrary){
            printf("pLibrary error ! \n");
            return -1;
        }

        Function* pVertexFn = pLibrary->newFunction( NS::String::string("vertexMain", NS::StringEncoding::UTF8StringEncoding));
        Function* pFragFn = pLibrary->newFunction( NS::String::string("fragmentMain", NS::StringEncoding::UTF8StringEncoding));

        // 创建描述符
        RenderPipelineDescriptor* pDesc = RenderPipelineDescriptor::alloc()->init();
        pDesc->setVertexFunction(pVertexFn);
        pDesc->setFragmentFunction(pFragFn);
        // 与 CAMetalLayer / CVPixelBuffer 保持相同的 PixelFormatBGRA8Unorm 格式。
        pDesc->colorAttachments()->object(0)->setPixelFormat(PixelFormat::PixelFormatBGRA8Unorm);
        
        renderPipelineState = ((Device *)device)->newRenderPipelineState(pDesc, &pError);
        if (!renderPipelineState){
            printf("create renderPipelineState error ! \n");
            return -1;
        }

        // 清理资源
        pDesc->release();
        pFragFn->release();
        pVertexFn->release();
        pLibrary->release();
        return 0;
    }

    // 创建时钟组件的管线
    int BackgroundRender::createTimePipeline(){
        std::string realPath = execPath + "../shader/time.metallib";
        NS::Error* pError = nullptr;
        Library* pLibrary = ((Device *)device)->newLibrary(NS::String::string(realPath.c_str(), NS::UTF8StringEncoding),
                                                                                &pError);
        if (!pLibrary){
            printf("pLibrary error ! \n");
            return -1;
        }

        Function* pVertexFn = pLibrary->newFunction(NS::String::string("vertexMain", NS::StringEncoding::UTF8StringEncoding));
        Function* pFragFn = pLibrary->newFunction(NS::String::string("fragmentMain", NS::StringEncoding::UTF8StringEncoding));
        if (!pVertexFn || !pFragFn){
            printf("time.metallib missing vertexMain or fragmentMain\n");
            if (pVertexFn) pVertexFn->release();
            if (pFragFn) pFragFn->release();
            pLibrary->release();
            return -1;
        }

        RenderPipelineDescriptor* pDesc = RenderPipelineDescriptor::alloc()->init();
        pDesc->setVertexFunction(pVertexFn);
        pDesc->setFragmentFunction(pFragFn);
        pDesc->colorAttachments()->object(0)->setPixelFormat(PixelFormat::PixelFormatBGRA8Unorm);
        timePipelineState = ((Device *)device)->newRenderPipelineState(pDesc, &pError);

        pDesc->release();
        pFragFn->release();
        pVertexFn->release();
        pLibrary->release();
        if (!timePipelineState){
            printf("create timePipelineState error: %s\n",
                   pError ? pError->localizedDescription()->utf8String() : "unknown error");
            return -1;
        }
        return 0;
    }

    // 如果加载静态图片需要创建Texture
    int BackgroundRender::createTexture(){
        Image image;
        if (loadImage(image, filePath) < 0){
            return -1;
        }
        TextureDescriptor* desc = MTL::TextureDescriptor::alloc()->init();
        desc->setPixelFormat(MTL::PixelFormatBGRA8Unorm);
        desc->setWidth(image.width);
        desc->setHeight(image.hight);
        desc->setUsage(MTL::TextureUsageShaderRead);

        Texture* texture_ = ((Device *)device)->newTexture(desc);
        if (!texture_){
            printf("create texture error ! \n");
            return -1;
        }
        
        Region region(0, 0, 0, image.width, image.hight, 1);
        texture_->replaceRegion(region, 0, image.data, 4 * image.width);
        texture = (void *)texture_;
        desc->release();
        return 0;
    }

    // 时间显示控件
    void BackgroundRender::createTimeWidget(){
        constexpr float interval = 0.02;
        constexpr float w = 0.04;
        constexpr float h = 0.08;
        constexpr float yStart = 0.7;
        constexpr float xStart = 0.38;

        std::vector<Vertex> vertexs(20);
        for (int i = 0; i < 5; i++){
            float x0 = i * (w + interval);
            float y0 = 0;
            float x1 = x0;
            float y1 = h;
            float x2 = x0 + w;
            
            float y2 = y1;
            float x3 = x2;
            float y3 = y0;

            Vertex *verts = &vertexs[i * 4];
            verts[0].position = { x0, y0 };
            verts[0].color = { 1.0, 0.0, 0.0, 1.0 };
            verts[1].position = { x1, y1 };
            verts[1].color = { 0.0, 1.0, 0.0, 1.0 };
            verts[2].position = { x2, y2 };
            verts[2].color = { 0.0, 0.0, 1.0, 1.0 };
            verts[3].position = { x3, y3 };
            verts[3].color = { 0.0, 1.0, 0.0, 1.0 };
        }
        
        // 创建buffer
        vertexBuffer = (void *)((Device *)device)->newBuffer(
            20 * sizeof(Vertex),
            MTL::ResourceStorageModeShared // 共享模式
        );

        // 创建顶点缓冲区
        indexBuffer = (void *)((Device *)device)->newBuffer(
            30 * sizeof(uint16_t),
            MTL::ResourceStorageModeShared
        );

        Vertex *dst = reinterpret_cast<Vertex *>(((MTL::Buffer *)vertexBuffer)->contents());
        memcpy(dst, vertexs.data(), vertexs.size() * sizeof(Vertex));

        uint16_t *indexs = reinterpret_cast<uint16_t *>(((MTL::Buffer *)indexBuffer)->contents());
        for (int i =0; i < 5; i++){
            const uint16_t start = i * 4;
            uint16_t *data = &indexs[i * 6];
            data[0] = start;
            data[1] = start + 1;
            data[2] = start + 2;
            data[3] = start;
            data[4] = start + 2;
            data[5] = start + 3;
        }

        pcBuffer = (void *)((Device *)device)->newBuffer(
           sizeof(PC),
            MTL::ResourceStorageModeShared
        );

        PC *pcBuf = reinterpret_cast<PC *>(((MTL::Buffer *)pcBuffer)->contents());
        pcBuf->anchorPx = { xStart, yStart };
        pcBuf->scale = 1.0f;
    }

    void BackgroundRender::createSampler(){
        SamplerDescriptor* samplerDesc = SamplerDescriptor::alloc()->init();
        samplerDesc->setMinFilter(MTL::SamplerMinMagFilterLinear);
        samplerDesc->setMagFilter(MTL::SamplerMinMagFilterLinear);
        sampler = ((Device *)device)->newSamplerState(samplerDesc);
        samplerDesc->release();
    }

    bool BackgroundRender::shouldPresentFrame(const MetalFrame& frame){
        const auto now = std::chrono::steady_clock::now();

        if (frame.startsNewTimeline || !presentationClockInitialized) {
            presentationClockInitialized = true;
            firstFramePts = frame.pts;
            firstFrameWallTime = now;
            return true;
        }

        const double pts = frame.pts;

        const auto frameTimeOffset = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
            std::chrono::duration<double>(pts - firstFramePts)
        );
        const auto targetWallTime = firstFrameWallTime + frameTimeOffset;
        if (targetWallTime > now) {
            std::this_thread::sleep_until(targetWallTime);
        }
        return true;
    }

    void BackgroundRender::draw(){
        CA::MetalLayer *layer = static_cast<CA::MetalLayer *>(metalLayer);
        CGSize size = layer->drawableSize();
        int32_t windowHeight = static_cast<int32_t>(size.height);
        int32_t windowWidth = static_cast<int32_t>(size.width);

        if (windowHeight <= 0 || windowWidth <= 0){
            return;
        }
        // 不使用macOS的桌面需要手动对资源进行控制
        NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();
        
        CA::MetalDrawable* drawable = layer->nextDrawable();
        if (!drawable) {
            pool->release();
            return;
        }

        MTL::Texture* texture_ = drawable->texture();
        MTL::RenderPassDescriptor* rpd = MTL::RenderPassDescriptor::alloc()->init();
        MTL::RenderPassColorAttachmentDescriptor* ca = rpd->colorAttachments()->object(0);
        ca->setTexture(texture_);
        ca->setLoadAction(MTL::LoadActionClear);
        ca->setStoreAction(MTL::StoreActionStore);
        ca->setClearColor(MTL::ClearColor(0.0, 0.0, 0.0, 1.0));

        MTL::CommandBuffer* cmd = ((CommandQueue *)commandQueue)->commandBuffer();
        MTL::RenderCommandEncoder* enc = cmd->renderCommandEncoder(rpd);
        
        // 设置纹理
        enc->setFragmentTexture((Texture *)texture, 0);
        enc->setFragmentSamplerState((SamplerState *)sampler, 0);
        // 
        enc->setRenderPipelineState((RenderPipelineState *)renderPipelineState);
        enc->drawPrimitives(MTL::PrimitiveTypeTriangle, NS::UInteger(0), NS::UInteger(3));

        // // 继续绘制其他管线
        // enc->setRenderPipelineState((MTL::RenderPipelineState *)timePipelineState);
        // enc->setVertexBuffer((MTL::Buffer *)vertexBuffer, 0, 0);  // [[buffer(0)]]：顶点
        // enc->setVertexBuffer((MTL::Buffer *)pcBuffer, 0, 1);      // [[buffer(1)]]：位置和缩放
        // enc->drawIndexedPrimitives(MTL::PrimitiveTypeTriangle, 5 * 6,
        //                             MTL::IndexTypeUInt16, (MTL::Buffer *)indexBuffer, 0);

        MTL::Viewport vp{};
        vp.originX = 0.0;
        vp.originY = 0.0;
        vp.width = static_cast<double>(windowWidth);
        vp.height = static_cast<double>(windowHeight);
        vp.znear = 0.0;
        vp.zfar = 1.0;
        enc->setViewport(vp);
        enc->endEncoding();
        cmd->presentDrawable(drawable);
        cmd->commit();

        rpd->release();
        pool->release();
    }

    void BackgroundRender::drawVideoFrame(){
        CA::MetalLayer *layer = static_cast<CA::MetalLayer *>(metalLayer);
        CGSize size = layer->drawableSize();
        int32_t windowHeight = static_cast<int32_t>(size.height);
        int32_t windowWidth = static_cast<int32_t>(size.width);

        if (windowHeight <= 0 || windowWidth <= 0){
            return;
        }
        // 不使用macOS的桌面需要手动对资源进行控制
        NS::AutoreleasePool* pool = NS::AutoreleasePool::alloc()->init();
        
        CA::MetalDrawable* drawable = layer->nextDrawable();
        if (!drawable) {
            pool->release();
            return;
        }

        // 每次取出一帧，映射成 Metal 纹理后作为 fragment texture 0 提交给管线。
        MetalFrame curFrame = videoDecoder.takeFrameFromSlot();
        void* pixelBuffer = curFrame.pixel;
        if (!pixelBuffer) {
            pool->release();
            return;
        }
        
        if (!shouldPresentFrame(curFrame)) {
            CVPixelBufferRelease((CVPixelBufferRef)pixelBuffer);
            pool->release();
            return;
        }

        MetalTextureBind frameTexture = videoDecoder.mapFrame(pixelBuffer);
        if (!frameTexture.mtlTexture) {
            CVPixelBufferRelease((CVPixelBufferRef)pixelBuffer);
            if (frameTexture.cvTexture) VideoDecoderGPU::freeCvTexture(frameTexture.cvTexture);
            pool->release();
            return;
        }

        MTL::Texture* texture_ = drawable->texture();
        MTL::RenderPassDescriptor* rpd = MTL::RenderPassDescriptor::alloc()->init();
        MTL::RenderPassColorAttachmentDescriptor* ca = rpd->colorAttachments()->object(0);
        ca->setTexture(texture_);
        ca->setLoadAction(MTL::LoadActionClear);
        ca->setStoreAction(MTL::StoreActionStore);
        ca->setClearColor(MTL::ClearColor(0.0, 0.0, 0.0, 1.0));

        MTL::CommandBuffer* cmd = ((CommandQueue *)commandQueue)->commandBuffer();
        if (!cmd) {
            VideoDecoderGPU::freeCvTexture(frameTexture.cvTexture);
            CVPixelBufferRelease((CVPixelBufferRef)pixelBuffer);
            rpd->release();
            pool->release();
            return;
        }
        MTL::RenderCommandEncoder* enc = cmd->renderCommandEncoder(rpd);
        
        // 设置纹理
        enc->setFragmentTexture((Texture *)frameTexture.mtlTexture, 0);
        enc->setFragmentSamplerState((SamplerState *)sampler, 0);
        // 
        enc->setRenderPipelineState((RenderPipelineState *)renderPipelineState);
        enc->drawPrimitives(MTL::PrimitiveTypeTriangle, NS::UInteger(0), NS::UInteger(3));

        // // 继续绘制其他管线
        // enc->setRenderPipelineState((MTL::RenderPipelineState *)timePipelineState);
        // enc->setVertexBuffer((MTL::Buffer *)vertexBuffer, 0, 0);  // [[buffer(0)]]：顶点
        // enc->setVertexBuffer((MTL::Buffer *)pcBuffer, 0, 1);      // [[buffer(1)]]：位置和缩放
        // enc->drawIndexedPrimitives(MTL::PrimitiveTypeTriangle, 5 * 6,
        //                             MTL::IndexTypeUInt16, (MTL::Buffer *)indexBuffer, 0);

        MTL::Viewport vp{};
        vp.originX = 0.0;
        vp.originY = 0.0;
        vp.width = static_cast<double>(windowWidth);
        vp.height = static_cast<double>(windowHeight);
        vp.znear = 0.0;
        vp.zfar = 1.0;
        enc->setViewport(vp);
        enc->endEncoding();
        cmd->presentDrawable(drawable);
        dispatch_group_enter(videoFrameCompletions);
        cmd->addCompletedHandler([group = videoFrameCompletions, frameTexture, pixelBuffer](MTL::CommandBuffer*) {
            VideoDecoderGPU::freeCvTexture(frameTexture.cvTexture);
            CVPixelBufferRelease((CVPixelBufferRef)pixelBuffer);
            dispatch_group_leave(group);
        });
        
        cmd->commit();
        rpd->release();
        pool->release();
    }

    int BackgroundRender::init(void *metalLayer, ShaderMode mod){
        this->metalLayer = metalLayer;
        this->mod = mod;
        if (createDevice() < 0) return -1;
        if (bindWindow() < 0) return -1;
        if (allocCommandQueue() < 0) return -1;
        // createTimeWidget();
        // if (createTimePipeline() < 0) return -1;
        if (buildShader() < 0) return -1;
        if (mod == ShaderMode::ModePic){
            if (createTexture() < 0)
                return -1;
        }
        createSampler();
        if (mod == ShaderMode::ModeVideo){
            videoFrameCompletions = dispatch_group_create();
            videoDecoder.initMetalTextureCache(device);
        }
        return 0;
    }

    void BackgroundRender::destroy(){
        if (videoFrameCompletions){
            dispatch_group_wait(videoFrameCompletions, DISPATCH_TIME_FOREVER);
            dispatch_release(videoFrameCompletions);
            videoFrameCompletions = nullptr;
        }
        presentationClockInitialized = false;
        if (sampler){
            ((SamplerState *)sampler)->release();
            sampler = nullptr;
        }

        if (texture){
            ((Texture *)texture)->release();
            texture = nullptr;
        }

        // if (indexBuffer){
        //     ((MTL::Buffer *)indexBuffer)->release();
        //     indexBuffer = nullptr;
        // }

        // if (pcBuffer){
        //     ((MTL::Buffer *)pcBuffer)->release();
        //     pcBuffer = nullptr;
        // }

        // if (vertexBuffer){
        //     ((MTL::Buffer *)vertexBuffer)->release();
        //     vertexBuffer = nullptr;
        // }

        // if (timePipelineState){
        //     ((RenderPipelineState *)timePipelineState)->release();
        //     timePipelineState = nullptr;
        // }

        if (renderPipelineState){
            ((RenderPipelineState *)renderPipelineState)->release();
            renderPipelineState = nullptr;
        }

        if (commandQueue){
            ((CommandQueue *)commandQueue)->release();
            commandQueue = nullptr;
        }

        if (device){
            ((Device *)device)->release();
            device = nullptr;
        }
    }

    void BackgroundRender::setFilepath(const std::string& file){
        this->filePath = file;
    }

    void BackgroundRender::setExecPath(const std::string& execPath){
        this->execPath = execPath;
    }

    int BackgroundRender::initVideoDecoder(const std::string& file){
        return videoDecoder.loadVideo(file.c_str(), nullptr);
    }

    int BackgroundRender::switchVideoDecoder(const std::string& file){
        return videoDecoder.switchVideo(file.c_str());
    }

    void BackgroundRender::cleanVideoDecoder(){
        videoDecoder.clean();
    }

    void BackgroundRender::startDecodeThread(){
        videoDecoder.startDecodeThread();
    }

    void BackgroundRender::stopDecodeThread(){
        videoDecoder.stopDecodeThread();
    }
}
