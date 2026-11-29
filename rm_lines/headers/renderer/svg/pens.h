#pragma once
#include "common/scene_items.h"
#include "renderer/renderer.h"
#include "renderer/rm_lines_stroker/rm_pens/colors.h"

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

    virtual double getSegmentWidth(Point point, double lastWidth) {
        return point.width / K;
    }

    virtual std::string getSegmentColor(Point point, double lastWidth) {
        return COLOR_TO_SVG_STR(color);
    }

    virtual double getSegmentOpacity(Point point, double lastWidth) {
        return baseStrokeOpacity;
    }

    virtual SvgBlendingModes getSegmentBlendingMode(Point point, double lastWidth) {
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
        30, color, 0.25, 0.65, baseBlendingMode) {
    }
};

class Highlighter : public HighlighterBasePen {
public:
    Highlighter(const Color color, const SvgBlendingModes baseBlendingMode = MULTIPLY) : HighlighterBasePen(
        color, baseBlendingMode) {
        strokeWidth = 30.0;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        return 30.0;
    }
};

class Fineliner : public SvgPen {
public:
    Fineliner(const double baseWidth, const Color color) : SvgPen(baseWidth, color) {
    }
};

class Ballpoint : public SvgPen {
public:
    Ballpoint(const double baseWidth, const Color color) : SvgPen(baseWidth, color) {
        segmentLength = 5;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        const double segmentWidth =
        (0.5 + point.pressure / 100.0 + point.width / 4.0
         - 0.5 * ((point.speed / 4.0) / 50.0)) * 2.0 * 2.3;
        return segmentWidth / K;
    }

    double getSegmentOpacity(Point point, double lastWidth) override {
        return getIntensity(point.speed, point.pressure);
    }

    static double getIntensity(const double speed, const double pressure) {
        return std::clamp(0.1 * -((speed / 4.0) / 35.0) + 1.2 * pressure / 255.0 + 0.6, 0.0, 1.0);
    }
};

class Marker : public SvgPen {
public:
    Marker(const double baseWidth, const Color color) : SvgPen(baseWidth, color) {
        segmentLength = 3;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        const double segmentWidth =
        (0.5 + point.pressure / 100.0 + point.width / 4.0
         - 0.5 * ((point.speed / 4.0) / 50.0)) * 2.0 * 2.3;
        return segmentWidth / K;
    }

    double getSegmentOpacity(Point point, double lastWidth) override {
        return std::clamp(0.1 * -((point.speed / 4.0) / 35.0) + 1.1 * point.pressure / 255.0 + 0.6,
                          0.0, 1.0);
    }
};

class Pencil : public SvgPen {
public:
    Pencil(const double baseWidth, const Color color) : SvgPen(baseWidth, color) {
        segmentLength = 2;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        const double segmentWidth = 20.0 * (
                                        (0.8 * baseWidth + 0.5 * point.pressure / 255.0) * (point.width / 2.6)
                                        - 0.1 * directionToTilt(point.direction)
                                        - 0.6 * (point.speed / 4.0) / 10.0);
        const double maxWidth = baseWidth * MAGIC_PENCIL_SIZE + point.width / 2.6;
        return std::max(12.0, std::min(segmentWidth, maxWidth)) / K;
    }

    double getSegmentOpacity(Point point, double lastWidth) override {
        double intensity = 0.1 * -(point.speed / 4.0 / 35.0)
                           + point.pressure / 255.0
                           - 0.1 * directionToTilt(point.direction)
                           + 0.02 * (point.width / 44.6);
        intensity = std::clamp(intensity, 0.01, 1.0);

        if (intensity < 0.2) {
            const double normalized = intensity / 0.2;
            return 0.4 + 0.6 * std::pow(normalized, 1.5);
        }
        return intensity;
    }
};

class MechanicalPencil : public SvgPen {
public:
    MechanicalPencil(const double baseWidth, const Color color)
        : SvgPen(baseWidth * MAGIC_PENCIL_SIZE * 1.01, color, 0.85) {
        segmentLength = 2;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        return point.width / K;
    }

    double getSegmentOpacity(Point point, double lastWidth) override {
        if (point.direction / 255.0 < 0.5) {
            return std::max(0.3, std::clamp(point.speed / 50.0 * point.pressure / 255.0, 0.0, 1.0));
        }
        return 0.85;
    }
};


class Brush : public SvgPen {
public:
    Brush(const double baseWidth, const Color color)
        : SvgPen(baseWidth, color) {
        segmentLength = 2;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        const double segmentWidth = 1.68 * (
                                        ((1.0 + (1.4 * point.pressure / 255.0)) * (point.width / 4.0))
                                        - (0.5 * directionToTilt(point.direction))
                                        - ((point.speed / 4.0) / 50.0)
                                    );

        return segmentWidth / K;
    }

    std::string getSegmentColor(Point point, double lastWidth) override {
        const double intensity = std::clamp(
            (
                std::pow(point.pressure / 255.0, 1.5)
                - 0.2 * ((point.speed / 4.0) / 50.0)
            ) * 1.5,
            0.0, 1.0);

        Color segmentColor = color;

        segmentColor.red = static_cast<uint8_t>(intensity * color.red);
        segmentColor.green = static_cast<uint8_t>(intensity * color.green);
        segmentColor.blue = static_cast<uint8_t>(intensity * color.blue);

        return COLOR_TO_SVG_STR(segmentColor);
    }
};


class Eraser : public SvgPen {
public:
    Eraser(const double baseWidth, const Color color)
        : SvgPen(baseWidth, color) {
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        return point.width / K;
    }

    CapStyle getStrokeLineCap() const override {
        return CapStyle::SquareCap;
    }
};

class EraseArea : public SvgPen {
public:
    EraseArea(const double baseWidth, const Color color)
        : SvgPen(baseWidth, color, 0.0) {
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        return point.width / K;
    }

    CapStyle getStrokeLineCap() const override {
        return CapStyle::SquareCap;
    }
};


class Calligraphy : public SvgPen {
public:
    Calligraphy(const double baseWidth, const Color color)
        : SvgPen(baseWidth, color) {
        segmentLength = 2;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        return point.width / K * 1.28;
    }
};


class Shader : public HighlighterBasePen {
public:
    explicit Shader(const double baseWidth, const Color color)
        : HighlighterBasePen(color, NORMAL) {
        this->baseWidth = baseWidth;
        strokeWidth = 30.0;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        const double segmentWidth = 30.0 * (
                                        (0.8 * baseWidth + 0.5 * point.pressure / 255.0) * (point.width / 2.6)
                                        - 0.1 * directionToTilt(point.direction)
                                        - 0.6 * (point.speed / 4.0) / 10.0);
        const double maxWidth = baseWidth * 64.0 + point.width / 1.2;
        return std::max(30.0, std::min(segmentWidth, maxWidth)) / K;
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
            if (!line->argbColor.has_value()) {
                baseColor = getHighlighterColorFromPalette(line->color);
            }
            return std::make_unique<Highlighter>(baseColor);
        case FINELINER_1:
        case FINELINER_2:
            return std::make_unique<Fineliner>(baseWidth, baseColor);
        case BALLPOINT_1:
        case BALLPOINT_2:
            return std::make_unique<Ballpoint>(baseWidth, baseColor);
        case CALLIGRAPHY:
            return std::make_unique<Calligraphy>(baseWidth, baseColor);
        case ERASER:
            return std::make_unique<Eraser>(baseWidth, baseColor);
        case ERASER_AREA:
            return std::make_unique<EraseArea>(baseWidth, baseColor);
        case MARKER_1:
        case MARKER_2:
            return std::make_unique<Marker>(baseWidth, baseColor);
        case MECHANICAL_PENCIL_1:
        case MECHANICAL_PENCIL_2:
            return std::make_unique<MechanicalPencil>(baseWidth, baseColor);
        case PAINTBRUSH_1:
        case PAINTBRUSH_2:
            return std::make_unique<Brush>(baseWidth, baseColor);
        case PENCIL_1:
        case PENCIL_2:
            return std::make_unique<Pencil>(baseWidth, baseColor);
        case SHADER:
            return std::make_unique<Shader>(baseWidth, baseColor);
        default:
            return std::make_unique<SvgPen>(20 * baseWidth, baseColor);
    }
}
