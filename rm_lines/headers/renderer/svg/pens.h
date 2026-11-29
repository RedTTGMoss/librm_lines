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
    }
};

class Fineliner : public SvgPen {
public:
    Fineliner(const double baseWidth, const Color color) : SvgPen(baseWidth, color) {
        this->baseWidth = baseWidth * MAGIC_PENCIL_SIZE;
    }
};

class Ballpoint : public SvgPen {
public:
    bool alternate = false;

    Ballpoint(const double baseWidth, const Color color) : SvgPen(baseWidth, color) {
        segmentLength = 5;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        double segmentWidth = (0.5 + point.pressure / 100.0) + (1.0 * point.width / 4.0) - 0.5 * (
                                  (point.speed / 4.0) / 50.0);
        segmentWidth *= 2.0;
        double intensity = getIntensity(point.speed, point.pressure);
        return (segmentWidth * (!alternate ? 1.0 : intensity) * 2.3) / K;
    }

    double getSegmentOpacity(Point point, double lastWidth) override {
        double intensity = getIntensity(point.speed, point.pressure);
        alternate = !alternate;
        return (!alternate ? 1.0 : intensity) * 0.8;
    }

    double getIntensity(double speed, double pressure) {
        return std::clamp((0.1 * -((speed / 4) / 35)) + (1.2 * pressure / 255) + 0.5, 0.0, 1.0);
    }
};

class Marker : public SvgPen {
public:
    Marker(const double baseWidth, const Color color) : SvgPen(baseWidth, color) {
        segmentLength = 3;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        return (3.36 * ((point.width / 4.0) - 0.4 * directionToTilt(point.direction)) + (0.1 * lastWidth)) / K;
    }
};

class Pencil : public SvgPen {
public:
    Pencil(const double baseWidth, const Color color) : SvgPen(baseWidth, color) {
        segmentLength = 2;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        double segmentWidth = 10.0 * ((((0.8 * baseWidth) + (0.5 * point.pressure / 255)) * (point.width / 3.0)) - (
                                          0.25 * std::pow(directionToTilt(point.direction), 2.1)) - (
                                          0.6 * (point.speed / 4.0) / 10.0));
        double maxWidth = baseWidth * MAGIC_PENCIL_SIZE;
        return std::max(3.0, std::min(segmentWidth, maxWidth)) / K;
    }

    double getSegmentOpacity(Point point, double lastWidth) override {
        const double opacity =
                (0.1 * -((point.speed / 4.0) / 35.0)) +
                (static_cast<double>(point.pressure) / 255.0);

        return std::clamp(opacity, 0.0, 1.0) - 0.1;
    }
};

class MechanicalPencil : public SvgPen {
public:
    MechanicalPencil(const double baseWidth, const Color color)
        : SvgPen(baseWidth * MAGIC_PENCIL_SIZE * 1.01, color, 0.85) {
        segmentLength = 2;
    }

    double getSegmentWidth(Point point, double lastWidth) override {
        const double width = SvgPen::getSegmentWidth(point, lastWidth);
        return std::max(5.0, width) / K;
    }

    double getSegmentOpacity(Point point, double lastWidth) override {
        if (point.direction / 255.0 < 0.5) {
            return std::max(
                0.3,
                std::clamp(point.speed / 50.0 * point.pressure / 255.0, 0.0, 1.0)
            );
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
        : SvgPen(baseWidth * 2.0, color) {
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
        const double segmentWidth = 2.16 * (
                                        ((1.0 + point.pressure / 255.0) * (point.width / 4.0))
                                        - (0.3 * directionToTilt(point.direction))
                                    ) + (0.1 * lastWidth);

        return segmentWidth / K;
    }
};


class Shader : public HighlighterBasePen {
public:
    explicit Shader(const Color color)
        : HighlighterBasePen(color, NORMAL) {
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
            return std::make_unique<Shader>(baseColor);
        default:
            return std::make_unique<SvgPen>(20 * baseWidth, baseColor);
    }
}
