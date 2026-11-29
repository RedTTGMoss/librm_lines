#pragma once
#include "common/scene_items.h"
#include "renderer/renderer.h"

enum SvgBlendingModes {
    NORMAL,
    MULTIPLY
};

std::string svgBlendingModeToString(const SvgBlendingModes mode) {
    switch (mode) {
        case NORMAL:
            return "normal";
        case MULTIPLY:
            return "multiply";
        default:
            return "normal";
    }
}

#define COLOR_TO_SVG_STR(color) std::format("rgb({}, {}, {})", color.red, color.green, color.blue)

class SvgPen {
public:
    double baseWidth;
    Color color;
    double baseOpacity;
    double baseStrokeOpacity;
    SvgBlendingModes baseBlendingMode;
    int segmentLength = 1000;
    double strokeWidth;

    virtual CapStyle getStrokeLineCap() const {
        return CapStyle::RoundCap;
    }

    virtual JoinStyle getStrokeLineJoin() const {
        return JoinStyle::RoundJoin;
    }

    SvgPen(const double baseWidth, const Color color, const double baseOpacity = 1, const double baseStrokeOpacity = 1,
           const SvgBlendingModes baseBlendingMode = NORMAL) : baseWidth(baseWidth), color(color),
                                                               baseOpacity(baseOpacity),
                                                               baseStrokeOpacity(baseStrokeOpacity),
                                                               baseBlendingMode(baseBlendingMode),
                                                               strokeWidth(baseWidth) {
    }

    double getSegmentWidth(Point point, double lastWidth) {
        return point.width / K;
    }

    std::string getSegmentColor(Point point, double lastWidth) {
        return COLOR_TO_SVG_STR(color);
    }

    double getSegmentOpacity(Point point, double lastWidth) {
        return baseStrokeOpacity;
    }

    SvgBlendingModes getSegmentBlendingMode(Point point, double lastWidth) {
        return baseBlendingMode;
    }

    std::string getLineCapString() {
        switch (getStrokeLineCap()) {
            case CapStyle::FlatCap:
                return "butt";
            case CapStyle::SquareCap:
                return "square";
            case CapStyle::RoundCap:
                return "round";
            default:
                return "round";
        }
    }

    std::string getLineJoinString() {
        switch (getStrokeLineJoin()) {
            case JoinStyle::BevelJoin:
                return "bevel";
            case JoinStyle::RoundJoin:
                return "round";
            default:
                return "round";
        }
    }
};

class HighlighterBasePen : public SvgPen {
public:
    CapStyle getStrokeLineCap() const override {
        return CapStyle::SquareCap;
    }

    HighlighterBasePen(const Color color, const SvgBlendingModes baseBlendingMode = NORMAL) : SvgPen(
        30, color, 0.25, 0.15, baseBlendingMode) {
    }
};

class Highlighter : public HighlighterBasePen {
public:
    Highlighter(const Color color, const SvgBlendingModes baseBlendingMode = MULTIPLY) : HighlighterBasePen(
        color, baseBlendingMode) {
    }
};

class Fineliner : public SvgPen {
public:
    Fineliner(const double baseWidth, const Color color) : SvgPen(baseWidth, color) {
        this->baseWidth = baseWidth * MAGIC_PENCIL_SIZE;
    }
};

std::unique_ptr<SvgPen> getSvgPen(const Line *line) {
    Color baseColor;
    if (line->argbColor.has_value()) {
        baseColor = line->argbColor.value();
    } else {
        baseColor = getColorFromPalette(line->color);
    }
    double baseWidth = line->thicknessScale / 10.0;
    switch (line->tool) {
        case HIGHLIGHTER_1:
        case HIGHLIGHTER_2:
            return std::make_unique<Highlighter>(baseColor);
        case FINELINER_1:
        case FINELINER_2:
            return std::make_unique<Fineliner>(baseWidth, baseColor);
        // case BALLPOINT_1:
        // case BALLPOINT_2:
        // case CALLIGRAPHY:
        // case ERASER:
        // case ERASER_AREA:
        // case MARKER_1:
        // case MARKER_2:
        // case MECHANICAL_PENCIL_1:
        // case MECHANICAL_PENCIL_2:
        // case PAINTBRUSH_1:
        // case PAINTBRUSH_2:
        // case PENCIL_1:
        // case PENCIL_2:
        // case SHADER:
        default:
            return std::make_unique<SvgPen>(20 * baseWidth, baseColor);
    }
}
