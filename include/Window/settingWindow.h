#pragma once

#include "Window.h"
#include "Items/button.h"
#include "Items/image.h"

#include "base/config.h"


namespace window{
    enum class settingItemType{
        LangSwitcher,
        Number,
        Text
    };
    class settingItem{
        std::string name,configName;
        core::ConfigItem* value=nullptr;
        int number=0;
        // 整行占位（相对内容区），滚动时用它算内容总高度
        core::Rect rect{};
        core::Rect nameRect{};
        static std::unique_ptr<core::Font> font;
        std::unique_ptr<window::TextButton> button=nullptr;
        std::unique_ptr<window::SvgImage> icon=nullptr;
        settingItemType type;
        void setButtonAction();
    public:
        settingItem(const core::Viewport& viewport, int number, const std::string& name, core::ConfigItem* value, settingItemType type=settingItemType::Text);
        void draw(SkCanvas* canvas);
        bool click(int button_number, int action){if(button) return button->click(button_number, action); return false;}
        // 这一行在窗口里的下边界（绝对像素），内容区据此算出还能滚多远
        float getRowBottom() const { return rect.getEY(); }
        // 命中判定收的是"条目自己的坐标"，滚动位移由调用方补回去
        bool mouseMove(float x, float y){ return button ? button->MouseMove(x, y) : false; }
    };
    class settingWindow: public Window{
        enum viewportName{Main, TitleBar, Content, ClassSwitcher, Items};
        enum class ClassName{General, Capture, Save, Upload};
        static constexpr int defaultTitleBarHeight = 50;
        int titleBarHeight=defaultTitleBarHeight;
        // 窗口由一个根 viewport 和两个根的子 viewport 组成；
        // 子 viewport 的坐标最终解析为窗口客户区坐标：
        //   viewport          整个客户区，(0,0) 起，width x height
        //   titleBarViewport  标题栏，(0,0) 起，width x titleBarHeight
        //   contentViewport   内容区，(0,titleBarHeight) 起，width x (height-titleBarHeight)
        // 窗口尺寸变化时由 updateViewports() 一次性同步，引用它们的坐标自动跟随
        bool isDragging=false;
        double lastMouseX=0, lastMouseY=0;
        double windowX=0, windowY=0;
        // 内容区向上滚过的像素数，0 表示停在顶部
        float scrollOffset=0;
        // 标题栏高度来自 Window（titleBarHeight / defaultTitleBarHeight），
        // 三份视口按它切分，这里不再单独定义
        //class,page,item
        std::unordered_map<ClassName, std::unique_ptr<std::vector<std::unique_ptr<settingItem>>>> settings;
        std::unordered_map<ClassName, std::unique_ptr<window::Button>> classButtons;
        ClassName currentClass=ClassName::General;
    public:
        settingWindow(int w, int h, const std::string& title);
        void onDraw(SkCanvas* canvas) override;
        // 内容还能往下滚多少像素：内容底部到内容区底边的距离
        float maxScroll() const;
        // 滚到指定位置，自动夹在 [0, maxScroll()] 内
        void setScrollOffset(float offset);
        float getScrollOffset() const { return scrollOffset; }
        // 标题栏高度
        int getTitleBarHeight() const { return titleBarHeight; }
        // 实际参与布局的标题栏高度：窗口太矮时会被压缩，内容区的 originY 就是它。
        // 画分隔线、判定"点到了标题栏"都用这个，而不是配置值本身。
        int getLayoutTitleBarHeight() const { return viewports.at(Content)->top(); }
        // 改标题栏高度后重新切分视口，已创建的控件会自动跟随
        void setTitleBarHeight(int h) {
            titleBarHeight = h;
            updateViewports();
        }
        void updateViewports() override;
    private:
        bool onMouseMove(float x, float y) override;
        bool onMouseButton(int button_number, int action, int mods) override;
        bool onMouseScroll(float xoffset, float yoffset) override;

        void drawClassSwitcher(SkCanvas* canvas);
        void drawItems(SkCanvas* canvas);

        void setupTitleBarButtons();
        void setupClassSwitcherButtons();
        void setupItems();
    };
}