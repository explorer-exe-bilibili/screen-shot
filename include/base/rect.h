#pragma once

#include <core/SkPoint.h>
#include <core/SkRect.h>
#include <cmath>
#include <string>

#include "Window/viewport.h"

namespace core {
    // 坐标的解析方式，三种空间互不干扰
    enum class ResolveMode {
        Absolute,   // 绝对像素，原样使用
        Ratio,      // 比例坐标 0~1，乘视口尺寸：0.5 → W * 0.5
        Anchor,     // 锚定像素，负值从右/下边算起：-50 → W - 50，正值仍从左边算起
    };

    // "坐标以这个视口为参照"，配合 Rect / Point 的构造使用：
    //   core::Rect(window.anchor(), -50, 0, 50, 50)  // 右上角往左数的一格 50x50
    struct Anchor {
        const Viewport* viewport = nullptr;
        ResolveMode mode = ResolveMode::Anchor;
    };

    // 在 rect.h 里定义，因为这里才见得到 Anchor 的完整定义
    inline Anchor Viewport::anchor() const {
        return Anchor{ this, ResolveMode::Anchor };
    }

    class Point {
        const Viewport* viewport = nullptr;   // 为空表示绝对像素坐标
        ResolveMode mode = ResolveMode::Absolute;
        float x=0, y=0;

        float boundW() const { return static_cast<float>(viewport ? viewport->width() : 0); }
        float boundH() const { return static_cast<float>(viewport ? viewport->height() : 0); }
        float originX() const { return static_cast<float>(viewport ? viewport->originX() : 0); }
        float originY() const { return static_cast<float>(viewport ? viewport->originY() : 0); }

        // 以视口为参照的坐标在读取时才解析，窗口尺寸变化后无需再逐个通知。
        // 比例/锚定坐标都叠加上视口原点，于是内容区不用自己加标题栏高度；
        // 绝对像素保持原样，永远是窗口客户区里的像素。
        static float resolve(float v, float bound, float origin, ResolveMode m) {
            switch (m) {
                case ResolveMode::Ratio:  return origin + v * bound;
                case ResolveMode::Anchor: return origin + (v < 0 ? bound + v : v);
                default:                  return v;
            }
        }
    public:
        // 绝对像素坐标
        Point(float x, float y) : x(x), y(y) {}
        // 比例坐标：按 viewport 的尺寸换算成像素
        Point(const Viewport& viewport, float x, float y) : viewport(&viewport), mode(ResolveMode::Ratio), x(x), y(y) {}
        // 锚定坐标：负值从右/下边算起
        Point(const Anchor& anchor, float x, float y) : viewport(anchor.viewport), mode(anchor.mode), x(x), y(y) {}
        Point() {}
        operator SkPoint() const { 
            return SkPoint::Make(getX(), getY());
        }
        void setViewport(const Viewport& vp) {
            viewport = &vp;
            if(mode == ResolveMode::Absolute) {
                mode = ResolveMode::Ratio;
            }
        }
        bool isRatio() const { return mode == ResolveMode::Ratio; }
        ResolveMode getMode() const { return mode; }
        const Viewport* getViewport() const { return viewport; }
        void setPosition(float x, float y) {
            this->x = x;
            this->y = y;
        }
        float getOX() const { return x; }
        float getOY() const { return y; }
        float getX() const { return resolve(x, boundW(), originX(), mode); }
        float getY() const { return resolve(y, boundH(), originY(), mode); }
        std::string toString() const {
            return "Point(" + std::to_string(getX()) + ", " + std::to_string(getY()) + ")";
        }
    };
    // 矩形，三种坐标空间：绝对像素、相对某个 Viewport 的比例（0~1）、相对某个
    // Viewport 的锚定像素（负值从右/下边算起）。
    //
    // 约定：
    //   * getX / getY / getEX / getEY / getWidth / getHeight / SkRect 返回换算后的绝对像素；
    //   * getOX / getOY / getOEX / getOEY 返回本坐标空间里的原始值；
    //   * setPosition / setWH / setX / setY / setWidth / setHeight / setEX / setEY /
    //     setStartPoint / setEndPoint 收的同样是原始值，而且不会改变坐标空间——
    //     比例矩形改完仍然是比例矩形，不会被绝对像素串味。
    class Rect {
        // 同一坐标空间里两点之间的距离，与方向无关：
        // 锚定矩形的原始值是逆序的（-50 那格要配 -100），必须取绝对值
        static float span(float a, float b) { return std::abs(b - a); }
    public:
        Point p1, p2;
        // 绝对像素坐标
        Rect(float x, float y, float width, float height) : p1(x, y), p2(x + width, y + height) {}
        // 比例坐标：按 viewport 的尺寸换算成像素
        Rect(const Viewport& viewport, float x, float y, float width, float height) : p1(viewport, x, y), p2(viewport, x + width, y + height) {}
        // 锚定坐标：负值从右/下边算起，正值仍从左边算起。
        // x 是要锚定的那条边，宽度朝窗口内侧延伸——
        //   Rect(anchor, -50, 0, 50, 50)  → 右边缘距右边 50，宽 50 → [W-100, W-50]
        //   Rect(anchor, -100, 0, 50, 50) → [W-150, W-100]
        //   Rect(anchor, -150, 0, 50, 50) → [W-200, W-150]
        // 于是 -50 / -100 / -150 各宽 50，正好无缝铺满右侧一横排。
        //
        // 所以负值一侧的另一个端点是往左减出来的：-50 要配 -100，而不是加回 0
        // （0 会被解析成"距左边 0"，把矩形整个拉到窗口左边去）。
        // 原始值在锚定空间里因此是逆序的，getWidth() 取两点跨度，不受方向影响。
        Rect(const Anchor& anchor, float x, float y, float width, float height)
            : p1(anchor,
                 (x < 0 ? x - std::abs(width)  : x),
                 (y < 0 ? y - std::abs(height) : y)),
              p2(anchor,
                 (x < 0 ? x : x + std::abs(width)),
                 (y < 0 ? y : y + std::abs(height))) {}
        Rect(const Point& p1, const Point& p2) : p1(p1), p2(p2) {}
        Rect(){}

        virtual bool contains(float px, float py) const {
            return px >= p1.getX() && px <= p2.getX() && py >= p1.getY() && py <= p2.getY();
        }
        virtual void setViewport(const Viewport& viewport) {
            p1.setViewport(viewport);
            p2.setViewport(viewport);
        }
        virtual bool isRatio() const { return p1.isRatio(); }
        virtual void setPosition(float x, float y, float width, float height) {
            p1.setPosition(x, y);
            p2.setPosition(x + width, y + height);
        }
        virtual void setWH(float width, float height) {
            p2.setPosition(p1.getOX() + width, p1.getOY() + height);
        }
        virtual void setX(float x) {
            // 用原始宽度，保证比例矩形的坐标空间不被绝对像素污染
            float width = getOEX() - getOX();
            p1.setPosition(x, p1.getOY());
            p2.setPosition(x + width, p2.getOY());
        }
        virtual void setY(float y) {
            float height = getOEY() - getOY();
            p1.setPosition(p1.getOX(), y);
            p2.setPosition(p2.getOX(), y + height);
        }
        virtual void setEX(float ex) {
            p2.setPosition(ex, p2.getOY());
        }
        virtual void setEY(float ey) {
            p2.setPosition(p2.getOX(), ey);
        }
        virtual void setStartPoint(const Point& p) {
            float width = getOEX() - getOX();
            float height = getOEY() - getOY();
            // 只取数值，不接管 p 的坐标空间
            p1.setPosition(p.getOX(), p.getOY());
            p2.setPosition(p.getOX() + width, p.getOY() + height);
        }
        virtual void setEndPoint(const Point& p) {
            p2.setPosition(p.getOX(), p.getOY());
        }
        virtual void setWidth(float width) {
            p2.setPosition(p1.getOX() + width, p2.getOY());
        }
        virtual void setHeight(float height) {
            p2.setPosition(p2.getOX(), p1.getOY() + height);
        }
        virtual float getX() const { return p1.getX(); }
        virtual float getY() const { return p1.getY(); }
        virtual float getEX() const { return p2.getX(); }
        virtual float getEY() const { return p2.getY(); }
        virtual float getWidth() const { return span(p1.getX(), p2.getX()); }
        virtual float getHeight() const { return span(p1.getY(), p2.getY()); }
        virtual float getOX() const {return p1.getOX();}
        virtual float getOY() const {return p1.getOY();}
        virtual float getOEX() const {return p2.getOX();}
        virtual float getOEY() const {return p2.getOY();}
        virtual operator SkRect() const {
            return SkRect::MakeLTRB(p1.getX(), p1.getY(), p2.getX(), p2.getY());
        }
        virtual std::string toString() const {
            return "Rect(" + std::to_string(getX()) + ", " + std::to_string(getY()) + ", " + std::to_string(getEX()) + ", " + std::to_string(getEY()) + ")";
        }
    };
    // 父矩形里的一个子矩形。
    //
    // 坐标约定（和 Rect 一致，只是"本坐标空间"换成了"相对父矩形"）：
    //   * 构造参数与所有修改接口收的都是相对父矩形的值：带 Viewport 构造时是 0~1 比例，
    //     不带时是像素偏移；
    //   * getX / getY / getEX / getEY / getWidth / getHeight / SkRect 返回换算到父矩形
    //     所在坐标系里的绝对像素；
    //   * getOX / getOY / getOEX / getOEY 返回相对父矩形的原始值。
    class SubRect: public Rect {
        Rect* parent=nullptr;
        // 相对父矩形的原始值 → 绝对像素
        float toAbsoluteX(float localX) const {
            if(!parent) return 0;
            return isRatio() ? parent->getX() + parent->getWidth() * localX
                             : parent->getX() + localX;
        }
        float toAbsoluteY(float localY) const {
            if(!parent) return 0;
            return isRatio() ? parent->getY() + parent->getHeight() * localY
                             : parent->getY() + localY;
        }
    public:
        SubRect(Rect* parent, float x, float y, float width, float height)
            : Rect(x, y, width, height), parent(parent) {}
        SubRect(Rect* parent, const Viewport& viewport, float x, float y, float width, float height)
            : Rect(viewport, x, y, width, height), parent(parent) {}

        Rect* getParent() const { return parent; }
        void setParent(Rect* newParent) { parent = newParent; }

        // 判定用换算后的绝对像素，并且不能超出父矩形
        bool contains(float px, float py) const override {
            if(px < getX() || px > getEX() || py < getY() || py > getEY()) {
                return false;
            }
            return !parent || parent->contains(px, py);
        }
        float getX() const override { return toAbsoluteX(p1.getOX()); }
        float getY() const override { return toAbsoluteY(p1.getOY()); }
        float getEX() const override { return toAbsoluteX(p2.getOX()); }
        float getEY() const override { return toAbsoluteY(p2.getOY()); }
        float getWidth() const override { return std::abs(getEX() - getX()); }
        float getHeight() const override { return std::abs(getEY() - getY()); }
        operator SkRect() const override{
            return SkRect::MakeLTRB(getX(), getY(), getEX(), getEY());
        }
        std::string toString() const override {
            return "SubRect(" + std::to_string(getX()) + ", " + std::to_string(getY()) + ", " + std::to_string(getEX()) + ", " + std::to_string(getEY()) + ")";
        }
    };
}
