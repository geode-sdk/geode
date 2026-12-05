#pragma once

#include <Geode/Result.hpp>
#include <Geode/cocos/platform/CCImage.h>
#include <Geode/cocos/textures/CCTexture2D.h>
#include <Geode/utils/cocos.hpp>
#include <Geode/utils/function.hpp>

namespace geode {
    void decodeTextureAsync(
        std::vector<uint8_t> data,
        cocos2d::CCImage::EImageFormat format,
        Function<void(Result<Ref<cocos2d::CCTexture2D>>)> callback
    );
}
