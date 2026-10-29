#include "Window/settingWindow.h"

#include "base/rect.h"
#include "base/log.h"
#include "icons.h"
#include "base/base.h"
#include "base/lang.h"

#include <memory>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#endif

using namespace window;
using namespace core;

void settingWindow::setupClassSwitcherButtons(){
    // TODO: 画分类切换器，暂时只有 General 一类
}
void settingWindow::setupItems(){
    this->settings[ClassName::General] = std::make_unique<std::vector<std::unique_ptr<settingItem>>>();
// 正文条目按内容区视口摆放，和标题栏各算各的
    this->settings[ClassName::General]->emplace_back(std::make_unique<settingItem>
        (*viewports[Items].get(), 0, LANG, &Config::getInstance().get(LANG), settingItemType::LangSwitcher));
    this->settings[ClassName::General]->emplace_back(std::make_unique<settingItem>
        (*viewports[Items].get(), 1, TITLE_BAR_HEIGHT, &Config::getInstance().get(TITLE_BAR_HEIGHT), settingItemType::Number));
}

settingWindow::settingWindow(int w, int h, const std::string& title) :
    Window(WindowType::SettingWindow, w, h, title) {
    titleBarHeight = Config::getInstance().get(TITLE_BAR_HEIGHT).toInt();
    if(titleBarHeight <= 0) titleBarHeight = defaultTitleBarHeight;
    updateViewports();
    setupTitleBarButtons();
    setupClassSwitcherButtons();
    setupItems();
}

float settingWindow::maxScroll() const {
    float contentBottom = 0;
    auto it = settings.find(ClassName::General);
    if(it != settings.end()){
        for(const auto& item: *it->second){
            contentBottom = std::max(contentBottom, item->getRowBottom());
        }
    }
    // 内容底部到内容区底边的距离，就是还能往下滚的像素数
    return std::max(0.0f, contentBottom - static_cast<float>(viewports.at(Content)->bottom()));
}

void settingWindow::setScrollOffset(float offset) {
    scrollOffset = std::clamp(offset, 0.0f, maxScroll());
}

void settingWindow::onDraw(SkCanvas* canvas) {
    // 标题栏：一条底边分隔线 + 右上角的窗口按钮
    SkPaint paint;
    paint.setColor(SK_ColorLTGRAY);
    const SkScalar barBottom = static_cast<SkScalar>(getLayoutTitleBarHeight());
    SkPoint points[2] = {{0, barBottom},
                         {static_cast<SkScalar>(width), barBottom}};
    canvas->drawLine(points[0], points[1], paint);
    for(auto& [name, button]: buttons){
        button->onDraw(canvas);
    }
    // 窗口变矮/变高后能滚的距离会变，画之前先夹一次
    setScrollOffset(scrollOffset);
    // 内容区：裁到自己的视口，正文再高也压不到标题栏上；
    // 再整体上移 scrollOffset，超出内容区的部分被裁掉，看起来就是滚动
    canvas->save();
    canvas->clipRect(SkRect::MakeLTRB(viewports[Content]->left(), viewports[Content]->top(),
                                      viewports[Content]->right(), viewports[Content]->bottom()));
    canvas->translate(0, -scrollOffset);
    drawClassSwitcher(canvas);
    drawItems(canvas);
    //绘制ClassSwitcher和Items的分界线
    SkPaint linePaint;
    linePaint.setColor(SK_ColorLTGRAY);
    linePaint.setStrokeWidth(1);
    canvas->drawLine(SkPoint::Make(0, 0), SkPoint::Make(viewports[ClassSwitcher]->width(), 0), linePaint);
    canvas->restore();
}

void settingWindow::drawClassSwitcher(SkCanvas* canvas){
    // TODO: 画分类切换器，暂时只有 General 一类
    
}

void settingWindow::drawItems(SkCanvas* canvas){
    auto it = settings.find(currentClass);
    if(it != settings.end()){
        for(auto& item: *it->second) item->draw(canvas);
    }
}

void settingWindow::setupTitleBarButtons(){
    core::Rect closeButtonRect{viewports[TitleBar]->anchor(), -0.1, 0, 50, 50};
    auto closeImage = std::make_shared<SvgImage>(std::make_shared<core::Rect>(closeButtonRect), Icons::All.at("closeWindow"));
    auto closeButton = std::make_unique<window::ImageButton>(closeButtonRect, closeImage);
    closeButton->setOnClick([this]() {
        this->hide();
    });
    buttons["close"] = std::move(closeButton);
    core::Rect maxlizeButtonRect{viewports[TitleBar]->anchor(), -50, 0, 50, 50};
    auto maxlizeImage = std::make_shared<SvgImage>(std::make_shared<core::Rect>(maxlizeButtonRect), Icons::All.at("maximize"));
    auto maxlizeButton = std::make_unique<window::ImageButton>(maxlizeButtonRect, maxlizeImage);
    maxlizeButton->setOnClick([this]() {
        glfwMaximizeWindow(this->window);
        buttons["maximize"]->setVisible(false);
        buttons["restore"]->setVisible(true);
    });
    buttons["maximize"] = std::move(maxlizeButton);
    core::Rect restoreButtonRect{viewports[TitleBar]->anchor(), -50, 0, 50, 50};
    auto restoreImage = std::make_shared<SvgImage>(std::make_shared<core::Rect>(restoreButtonRect), Icons::All.at("restore"));
    auto restoreButton = std::make_unique<window::ImageButton>(restoreButtonRect, restoreImage);
    restoreButton->setOnClick([this]() {
        glfwRestoreWindow(this->window);
        buttons["restore"]->setVisible(false);
        buttons["maximize"]->setVisible(true);
    });
    restoreButton->setVisible(false);
    buttons["restore"] = std::move(restoreButton);
    core::Rect minimizeButtonRect{viewports[TitleBar]->anchor(), -100, 0, 50, 50};
    auto minimizeImage = std::make_shared<SvgImage>(std::make_shared<core::Rect>(minimizeButtonRect), Icons::All.at("minimize"));
    auto minimizeButton = std::make_unique<window::ImageButton>(minimizeButtonRect, minimizeImage);
    minimizeButton->setOnClick([this]() {
        glfwIconifyWindow(this->window);
    });
    buttons["minimize"] = std::move(minimizeButton);
}

void settingWindow::updateViewports(){
    Window::updateViewports();
	const int bar = std::max(0, std::min(titleBarHeight, height));

    // 控件和 Rect 会保存这些 Viewport 的地址，resize 时只能更新对象，不能替换对象。
    if(!viewports.contains(TitleBar)){
        viewports[TitleBar] = std::make_unique<core::Viewport>();
    }
    if(!viewports.contains(Content)){
        viewports[Content] = std::make_unique<core::Viewport>();
    }
    if(!viewports.contains(ClassSwitcher)){
        viewports[ClassSwitcher] = std::make_unique<core::Viewport>();
    }
    if(!viewports.contains(Items)){
        viewports[Items] = std::make_unique<core::Viewport>();
    }
	viewports[TitleBar]->setChildBounds(*viewports[Main], 0, 0, width, bar);
	viewports[Content]->setChildBounds(*viewports[Main], 0, bar, width, std::max(0, height - bar));
    viewports[ClassSwitcher]->setChildBounds(*viewports[Content], 0, 0, width*0.3, std::max(0, height - bar));
    viewports[Items]->setChildBounds(*viewports[Content], width*0.3, 0, width*0.7, std::max(0, height - bar));
}

bool settingWindow::onMouseMove(float x, float y) {
    if(isDragging){
        double dx = x - lastMouseX;
        double dy = y - lastMouseY;
        windowX += dx;
        windowY += dy;
        glfwSetWindowPos(window, static_cast<int>(windowX), static_cast<int>(windowY));
        lastMouseX = x;
        lastMouseY = y;
        return true;
    }
    // 非拖动时也持续跟踪鼠标位置，保证按下时 lastMouseY 是最新值
    lastMouseX = x;
    lastMouseY = y;
    bool result = Window::onMouseMove(x, y);
    // 内容区里的条目整体上移了 scrollOffset，命中判定要用条目自己的坐标，
    // 所以把鼠标 y 加回去再交给它们
    if(y >= viewports[Content]->top() && y <= viewports[Content]->bottom()){
        auto it = settings.find(currentClass);
        if(it != settings.end()){
            for(auto& item: *it->second) result |= item->mouseMove(x, y + scrollOffset);
        }
    }
    return result;
}

bool settingWindow::onMouseButton(int button_number, int action, int mods) {
    bool result = false;
    result |= Window::onMouseButton(button_number, action, mods);
    if(button_number == GLFW_MOUSE_BUTTON_LEFT){
        if(action == GLFW_PRESS){
            // 点在标题栏上：交给系统/手动拖动窗口（用布局后的高度，不是配置值）
            if(lastMouseY < getLayoutTitleBarHeight()){
#ifdef _WIN32
                // Windows：交给系统原生拖动（HTCAPTION），平滑且无闪烁
                HWND hwnd = glfwGetWin32Window(window);
                ReleaseCapture();
                SendMessage(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
#else
                // 非 Windows：手动增量拖动
                // 用当前鼠标位置和窗口位置初始化拖动基准，避免首次移动时跳变
                glfwGetCursorPos(window, &lastMouseX, &lastMouseY);
                int wx = 0, wy = 0;
                glfwGetWindowPos(window, &wx, &wy);
                windowX = wx;
                windowY = wy;
                isDragging = true;
#endif
                result |= true;
                return result;
            }
        }else if(action == GLFW_RELEASE){
            isDragging = false;
            for(auto& [name, button]: buttons) result |= button->click(button_number, action);
            for(auto& item: *(settings[currentClass].get())){
                result |= item->click(button_number, action);
            }
            return result;
        }
    }
    return result;
}


bool settingWindow::onMouseScroll(float xoffset, float yoffset) {
    if(Window::onMouseScroll(xoffset, yoffset)) return true;
    // 只有指针落在内容区才滚动：标题栏不参与
    if(lastMouseY < viewports[Content]->top() || lastMouseY > viewports[Content]->bottom()) return false;
    if(maxScroll() <= 0) return false;
    // 滚轮一格按 50 像素算，向上滚 yoffset > 0 → 内容往上走
    setScrollOffset(scrollOffset - yoffset * 50.0f);
    return true;
}