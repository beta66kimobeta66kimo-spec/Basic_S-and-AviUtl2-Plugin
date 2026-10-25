#include "DataViewTransition.h"

#include <cassert>
#include <iostream>

int main()
{
    using namespace DataModel;
    Rendering::RgbaSurface source, destination, first, repeated;
    assert(source.Resize(8, 3) && destination.Resize(8, 3));
    source.Clear({255, 0, 0, 255});
    destination.Clear({0, 0, 255, 255});
    const auto sourcePixel = source.Pixel(2, 1);
    const auto destinationPixel = destination.Pixel(2, 1);
    for (const auto effect : {DatasetViewTransitionEffect::None,
        DatasetViewTransitionEffect::Crossfade,
        DatasetViewTransitionEffect::Slide,
        DatasetViewTransitionEffect::Reveal})
    {
        DataViewTransitionSpecification spec{effect, 400, 0};
        assert(EvaluateDataViewTransition(source, destination, spec, 0, first));
        assert(first.Pixel(2, 1) == source.Pixel(2, 1));
        assert(EvaluateDataViewTransition(source, destination, spec, 400, first));
        assert(first.Pixel(2, 1) == destination.Pixel(2, 1));
        assert(EvaluateDataViewTransition(source, destination, spec, 200, first));
        assert(EvaluateDataViewTransition(source, destination, spec, 200, repeated));
        for (int y = 0; y < first.Height(); ++y)
            for (int x = 0; x < first.Width(); ++x)
                assert(first.Pixel(x, y) == repeated.Pixel(x, y));
        Rendering::RgbaSurface later, earlier;
        assert(EvaluateDataViewTransition(source, destination, spec, 350, later));
        assert(EvaluateDataViewTransition(source, destination, spec, 50, earlier));
        assert(EvaluateDataViewTransition(source, destination, spec, 350, repeated));
        for (int y = 0; y < later.Height(); ++y)
            for (int x = 0; x < later.Width(); ++x)
                assert(later.Pixel(x, y) == repeated.Pixel(x, y));
        assert(source.Pixel(2, 1) == sourcePixel &&
            destination.Pixel(2, 1) == destinationPixel);
    }
    DataViewTransitionSpecification instant{DatasetViewTransitionEffect::Crossfade,0,0};
    assert(EvaluateDataViewTransition(source,destination,instant,1,first) &&
        first.Pixel(0,0)==destination.Pixel(0,0));
    std::cout << "Data View transition tests passed\n";
}
