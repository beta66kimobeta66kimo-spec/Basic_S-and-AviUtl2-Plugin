#pragma once
#include "ImagePlacement.h"
#include "ImageResource.h"

class IImageRenderBackend
{
public:
    virtual ~IImageRenderBackend() = default;
    virtual bool DrawImageResource(const ImageResource& resource,
        const ImagePlacement& placement, double alpha) = 0;
};
