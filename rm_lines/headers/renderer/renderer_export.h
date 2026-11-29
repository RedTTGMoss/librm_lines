#pragma once

#include <renderer/renderer.h>

extern std::unordered_map<std::string, std::shared_ptr<Renderer> > globalRendererMap;

std::shared_ptr<Renderer> getRenderer(const std::string &treeId);


EXPORT const char *makeRenderer(const char *treeId, int pageType, bool landscape);

EXPORT int destroyRenderer(const char *rendererId);

EXPORT const char *getParagraphs(const char *rendererId);

EXPORT const char *getAnchors(const char *rendererId);

EXPORT const char *getLayers(const char *rendererId);

EXPORT const char *getLayerFull(const char *rendererId, const char *stringLayerId);

EXPORT bool textToMdFile(const char *rendererId, const char *outputFile);

EXPORT const char *textToMd(const char *rendererId);

EXPORT bool textToTxtFile(const char *rendererId, const char *outputFile);

EXPORT const char *textToTxt(const char *rendererId);

EXPORT bool textToHtmlFile(const char *rendererId, const char *outputFile);

EXPORT const char *textToHtml(const char *rendererId);

EXPORT void getFrame(
    const char *rendererId, uint32_t *data, size_t dataSize,
    int x, int y,
    int frameWidth, int frameHeight,
    int width, int height,
    bool antialias
);

EXPORT bool toSvgFile(const char *rendererId, const char *outputFile);

EXPORT RendererConfig *getConfig(const char *rendererId);

EXPORT void setTemplate(const char *rendererId, const char *templateName);

EXPORT const char *getSizeTracker(const char *rendererId, const char *layerId);

EXPORT void addImage(const char *rendererId, const char *uuid, const char *path);

EXPORT void setBackdrop(
    const char *rendererId,
    const uint8_t *data,
    size_t size,
    uint32_t width,
    uint32_t height,
    uint32_t stride
);
