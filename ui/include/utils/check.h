#pragma once
#include <SDL3/SDL.h>

// 检查是否支持GPU渲染
namespace UI{
    static inline bool gpuIsAvailable(){
        SDL_PropertiesID props = SDL_CreateProperties();

#ifdef MacOSX_
        SDL_SetBooleanProperty(
            props,
            SDL_PROP_GPU_DEVICE_CREATE_SHADERS_MSL_BOOLEAN,
            true
        );

        SDL_SetBooleanProperty(
            props,
            SDL_PROP_GPU_DEVICE_CREATE_SHADERS_METALLIB_BOOLEAN,
            true
        );

        SDL_SetStringProperty(
            props,
            SDL_PROP_GPU_DEVICE_CREATE_NAME_STRING,
            "metal"
        );
#endif

#ifdef WIN32_

#endif
        bool available = SDL_GPUSupportsProperties(props);
        SDL_DestroyProperties(props);
        return available;
    }
}