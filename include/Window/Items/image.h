#pragma once

#include "base/rect.h"
#include <core/SkCanvas.h>
#include <resvg.h>

namespace window {

    class Image{
    protected:
        int width=0;
        int height=0;   
        std::shared_ptr<core::Rect> rect=nullptr;
    public:
        Image(){}
        Image(std::shared_ptr<core::Rect> rect) : rect(rect), width(rect->getWidth()), height(rect->getHeight()) {}
        void setRect(std::shared_ptr<core::Rect> rect){this->rect = rect; this->width = rect->getWidth(); this->height = rect->getHeight();resizeImage();}
        void setSize(int width, int height){this->width = width; this->height = height;resizeImage();}
        int getWidth() const { return width; }
        int getHeight() const { return height; }
        const std::shared_ptr<core::Rect> getRect() const { return rect; }

        virtual void draw(SkCanvas* canvas) = 0;
        // 按 rect 的当前尺寸重新生成位图；比例坐标会在绘制时自动同步，无需外部通知
        virtual void resizeImage()=0;
    };

    class SvgImage : public Image{
        resvg_render_tree* tree = nullptr;
        sk_sp<SkImage> skImage=nullptr;
        const char* svgCode=nullptr;
        bool needRebuildTree=true;
        void praseSvg();
        // rect 尺寸变了才重新栅格化（窗口缩放时由 draw() 自动触发）
        void syncSize();
    public:
        SvgImage(std::shared_ptr<core::Rect> rect, const char* svgCode) : Image(rect), svgCode(svgCode) {praseSvg();}
        SvgImage(){}
        ~SvgImage();
        // SvgImage 拥有裸指针 tree，浅拷贝会导致双重释放，禁止拷贝。
        SvgImage(const SvgImage&) = delete;
        SvgImage& operator=(const SvgImage&) = delete;
        void draw(SkCanvas* canvas) override;
        void resizeImage() override;
        void setSvgCode(const char* svgCode);
        void init(std::shared_ptr<core::Rect> rect, const char* svgCode);
    };
}