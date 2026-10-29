#pragma once

#include <atomic>

namespace core {
    struct Anchor;

    // 窗口里的一块矩形区域：既有尺寸，也有自己在窗口客户区里的原点。
    // 它同时是比例坐标（相对坐标）和锚定坐标的参照。
    //
    // 每个 Window 持有一个根 viewport 和两个挂在根上的子 viewport：
    //   viewport          整个窗口客户区，原点 (0,0)，尺寸 (width, height)
    //   titleBarViewport  标题栏，原点 (0,0)，尺寸 (width, titleBarHeight)
    //   contentViewport   内容区，原点 (0, titleBarHeight)，尺寸 (width, height - titleBarHeight)
    //
    // 视口只保存坐标的指针，所以窗口尺寸变化时在各自的 Viewport 上 setBounds() 一次，
    // 引用了它的 Point / Rect 读取时自动跟随——不需要再逐个调用 resize()，
    // 多个视口、多个窗口之间也不会互相干扰。
    //
    // 注意原点的作用范围：比例坐标和锚定坐标都会加上原点，
    // 于是内容区里可以直接写 0~1 的比例，不用手动给 y 加标题栏高度；
    // 而绝对像素坐标（不带 Viewport 构造的 Point / Rect）始终是窗口像素，不受影响。
    //
    // 生命周期：Viewport 必须比引用它的坐标活得久。控件都由窗口持有，天然满足；
    // 不要把它建在会先于坐标销毁的地方。
    class Viewport {
    public:
        Viewport() = default;
        Viewport(int width, int height) { setSize(width, height); }
        Viewport(int x, int y, int width, int height) { setBounds(x, y, width, height); }
        Viewport(const Viewport&) = delete;
        Viewport& operator=(const Viewport&) = delete;

        void setSize(int width, int height) {
            w.store(width, std::memory_order_relaxed);
            h.store(height, std::memory_order_relaxed);
        }

        // 本视口左上角在窗口客户区里的像素位置
        void setOrigin(int x, int y) {
            ox.store(x, std::memory_order_relaxed);
            oy.store(y, std::memory_order_relaxed);
        }

        // 尺寸和原点一起改，窗口 resize 时调用
        void setBounds(int x, int y, int width, int height) {
            parent = nullptr;
            setOrigin(x, y);
            setSize(width, height);
        }

        // 将本视口挂到 parent 上，x/y 是相对父视口左上角的偏移。
        // 对外暴露的原点仍然是窗口客户区坐标，现有 Rect 和命中测试无需改动。
        void setChildBounds(const Viewport& parentViewport,
                            int x, int y, int width, int height) {
            parent = &parentViewport;
            setOrigin(x, y);
            setSize(width, height);
        }

        // 将本视口挂到 parent 上，参数按父视口尺寸的比例解释。
        // 例如 (0.25f, 0.0f, 0.75f, 1.0f) 表示父视口右侧四分之三。
        // 计算后的原点和尺寸仍保存在子视口中，调用方应在父视口尺寸变化后重新设置。
        void setChildRatioBounds(const Viewport& parentViewport,
                                 float x, float y, float width, float height) {
            setChildBounds(
                parentViewport,
                static_cast<int>(parentViewport.width() * x),
                static_cast<int>(parentViewport.height() * y),
                static_cast<int>(parentViewport.width() * width),
                static_cast<int>(parentViewport.height() * height));
        }

        int width() const { return w.load(std::memory_order_relaxed); }
        int height() const { return h.load(std::memory_order_relaxed); }
        int originX() const {
            const int localX = ox.load(std::memory_order_relaxed);
            return parent ? parent->originX() + localX : localX;
        }
        int originY() const {
            const int localY = oy.load(std::memory_order_relaxed);
            return parent ? parent->originY() + localY : localY;
        }

        // 视口在窗口客户区里的四条边（绝对像素），做 canvas 裁切时用得上
        int left() const { return originX(); }
        int top() const { return originY(); }
        int right() const { return originX() + width(); }
        int bottom() const { return originY() + height(); }
        bool empty() const { return width() <= 0 || height() <= 0; }

        // 以本视口为参照的锚定坐标：负值从右/下边算起（-50 → right() - 50）。
        // Anchor 定义在 rect.h，这里只前置声明，两边都不会被对方拖进来。
        Anchor anchor() const;

    private:
        const Viewport* parent = nullptr;
        std::atomic<int> ox{ 0 };
        std::atomic<int> oy{ 0 };
        std::atomic<int> w{ 0 };
        std::atomic<int> h{ 0 };
    };
}
