#include "Window/Items/button.h"
#include "Window/Items/image.h"

#include "base/log.h"
#include "base/base.h"

#include <core/SkImage.h>
#include <resvg.h>
#include <algorithm>
#include <vector>

using namespace core;
using namespace window;

Button::Button (const Rect& rect) : rect(rect) {}

void Button::onDraw(SkCanvas* canvas) {
    if(!visible) return;
    SkPaint paint;
    paint.setColor(isHovered ? backgroundHoverColor : backgroundColor);
    paint.setAntiAlias(true);
    if(borderRadius > 0) {
        canvas->drawRoundRect(rect, borderRadius, borderRadius, paint);
    } else {
        canvas->drawRect(rect, paint);
    }
    draw(canvas);
    if(borderWidth > 0) {
        SkPaint borderPaint;
        borderPaint.setColor(borderColor);
        borderPaint.setStyle(SkPaint::kStroke_Style);
        borderPaint.setStrokeWidth(borderWidth);
        borderPaint.setAntiAlias(true);
        float halfBorderWidth = borderWidth / 2.0f;
        Rect borderRect = rect;
        borderRect.setX(borderRect.getOX() + halfBorderWidth);
        borderRect.setY(borderRect.getOY() + halfBorderWidth);
        borderRect.setWidth(borderRect.getWidth() - 2 * halfBorderWidth);
        borderRect.setHeight(borderRect.getHeight() - 2 * halfBorderWidth);
        if(borderRadius > 0) {
            canvas->drawRoundRect(borderRect, borderRadius, borderRadius, borderPaint);
        } else {
            canvas->drawRect(borderRect, borderPaint);
        }
    }
    if(core::isDebug) {
        SkPaint debugPaint;
        debugPaint.setColor(SK_ColorRED);
        debugPaint.setStyle(SkPaint::kStroke_Style);
        debugPaint.setStrokeWidth(1.0f);
        debugPaint.setAntiAlias(true);
        canvas->drawRect(rect, debugPaint);
    }
}

void Button::draw(SkCanvas* canvas) {
}

TextButton::TextButton(const std::string& text, core::Font* font, const core::Color& textColor) : Button(), font(font), textColor(textColor) {
    this->text = text;
}

void TextButton::draw(SkCanvas* canvas) {
    if(!font || !showText) return;
    SkPaint paint;
    paint.setColor(textColor);
    font->drawText(canvas, text, rect, paint, 1.0f, TextMode::Fit, { HAlign::Center, VAlign::Middle });
}

void ImageButton::draw(SkCanvas* canvas) {
    if(image) {
        image->draw(canvas);
    }
}

SvgImage::~SvgImage() {
    if (tree) {
        resvg_tree_destroy(tree);
        tree = nullptr;
    }
}

void SvgImage::praseSvg() {
    if(!rect) {
        Log.level(Level::ERROR) << "SVG image has no rect"<< op::endl;
        return;
    }
    if(!svgCode) {
        Log.level(Level::ERROR) << "SVG code is null"<< op::endl;
        return;
    }
    if(width <= 0 || height <= 0) {
        // 尺寸还没确定（比例坐标要等窗口尺寸就绪），draw() 会在尺寸可用后自动补上
        return;
    }
    if(needRebuildTree) {
        needRebuildTree = false;
        if (tree) {
            resvg_tree_destroy(tree);
            tree = nullptr;
        }
        resvg_options* options = resvg_options_create();
        if(!options) {
            Log.level(Level::ERROR) << "Failed to create resvg options"<< op::endl;
            return;
        }
        int err=resvg_parse_tree_from_data(svgCode, strlen(svgCode), options, &tree);
        resvg_options_destroy(options);
        if(err!=0 || !tree) {
            Log.level(Level::ERROR) << "Failed to parse SVG code, error code: " << err  << "svg code: " << svgCode << op::endl;
            tree = nullptr;
            return;
        }
    }
    if(!tree) {
        // 没有可用的渲染树（尚未解析成功），跳过渲染
        return;
    }
    resvg_size size = resvg_get_image_size(tree);
    float scaleX = static_cast<float>(width) / size.width;
    float scaleY = static_cast<float>(height) / size.height;
    float scale = std::min(scaleX, scaleY);
    float newWidth = size.width * scale;
    float newHeight = size.height * scale;
    float offsetX = (width - newWidth) / 2.0f;
    float offsetY = (height - newHeight) / 2.0f;

    resvg_transform transform;
    transform.a = scale;
    transform.b = 0;
    transform.c = 0;
    transform.d = scale;
    transform.e = offsetX;
    transform.f = offsetY;

    SkImageInfo info = SkImageInfo::Make(width, height, kRGBA_8888_SkColorType, kPremul_SkAlphaType);
    SkBitmap bitmap;
    if (!bitmap.tryAllocPixels(info)) {
        Log.level(Level::ERROR) << "Failed to allocate pixels for SVG image"<< op::endl;
        return;
    }
    resvg_render(tree, transform, width, height, reinterpret_cast<char*>(bitmap.getPixels()));
    skImage = SkImages::RasterFromBitmap(bitmap);
}

void SvgImage::syncSize() {
    if(!rect) {
        return;
    }
    int targetWidth = static_cast<int>(rect->getWidth());
    int targetHeight = static_cast<int>(rect->getHeight());
    if(targetWidth <= 0 || targetHeight <= 0) {
        // 尺寸（或视口）还没就绪，等下一帧
        return;
    }
    if(targetWidth == width && targetHeight == height) {
        // 尺寸没变，现成的位图还能用
        return;
    }
    width = targetWidth;
    height = targetHeight;
    praseSvg();
}

void SvgImage::draw(SkCanvas* canvas) {
    if(!rect) {
        return;
    }
    syncSize();
    if(!skImage) {
        // 尺寸未就绪或解析失败：praseSvg 已经报过具体原因，这里静默跳过
        return;
    }
    canvas->drawImage(skImage, rect->getX(), rect->getY());
}

void SvgImage::resizeImage() {
    praseSvg();
}

void SvgImage::setSvgCode(const char* svgCode) {
    this->svgCode = svgCode;
    needRebuildTree = true;
    praseSvg();
}

void SvgImage::init(std::shared_ptr<core::Rect> rect, const char* svgCode) {
    this->rect = rect;
    this->svgCode = svgCode;
    this->width = rect ? static_cast<int>(rect->getWidth()) : 0;
    this->height = rect ? static_cast<int>(rect->getHeight()) : 0;
    this->needRebuildTree = true;
    praseSvg();
}