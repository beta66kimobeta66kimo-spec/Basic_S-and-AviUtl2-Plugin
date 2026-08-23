#pragma once

#include "Color.h"

enum class ReferenceLineOrientation
{
    Horizontal = 0,
    Vertical = 1,
};

enum class ReferenceLineStyle
{
    Solid = 0,
    Dashed = 1,
    Dotted = 2,
};

// Filter SELECT values are a public host contract, not an enum ordinal
// contract. Keep the conversion explicit at every host/runtime boundary.
constexpr ReferenceLineStyle ReferenceLineStyleFromFilterValue(int value)
{
    switch (value)
    {
    case 1: return ReferenceLineStyle::Dashed;
    case 2: return ReferenceLineStyle::Dotted;
    case 0:
    default: return ReferenceLineStyle::Solid;
    }
}

enum class ReferenceLineSource
{
    Mean = 0,
    Median = 1,
    CustomValue = 2,
    Q1 = 3,
    Q3 = 4,
    ZeroLine = 5,
};

// Formal-only foundation. Gate A intentionally does not attach this model to
// host storage or drawing; later gates resolve its source and render it.
struct ReferenceLine
{
    bool enabled = false;
    ReferenceLineSource source = ReferenceLineSource::Mean;
    float value = 0.0f;
    ReferenceLineOrientation orientation = ReferenceLineOrientation::Horizontal;
    Color color = Colors::Black;
    float width = 1.0f;
    float opacity = 1.0f;
    ReferenceLineStyle style = ReferenceLineStyle::Solid;
};

bool IsValidReferenceLine(const ReferenceLine& line);
