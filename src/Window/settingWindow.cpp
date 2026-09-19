#include "Window/settingWindow.h"

#include "rect.h"
#include "log.h"
#include "icons.h"
#include "base.h"
#include "lang.h"

#include <memory>

#ifdef _WIN32
#include <windows.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#endif

using namespace window;
using namespace core;

enum button_name{
    close,
    maxlize,
    restore,
    minilize,
};


std::unique_ptr<core::Font> settingItem::font = nullptr;

settingItem::settingItem(int number, const std::string& name,ConfigItem* value, int windowWidth, int windowHeight):number(number),name(name),value(value){
    if(!font){
        font = std::make_unique<core::Font>();
        std::string fontPath = core::appPath+"/files/fonts/text.ttf";
        font->loadFromFile(fontPath, 24);
    }
    float y=0.1f*number+0.15f;
    float yend=y+0.08f;
    icon = std::make_unique<window::SvgImage>();
    icon->init(std::make_shared<core::Rect>(0.05f, y, 0.1f, yend, true), Icons::All.at(name), windowWidth, windowHeight);
    rect = core::Rect(0.05f, y, 0.08f, 0.08f);
    rect.resize(windowWidth, windowHeight);
    namePoint = core::Point(0.14f, y);
    namePoint.resize(windowWidth, windowHeight);
    button = std::make_unique<window::TextButton>(value->toString(), font.get(), core::Color(200,200,200));
    button->resize(windowWidth, windowHeight);
    button->setRect(core::Rect(0.7f, y, 0.95f, yend));
    button->setBorderColor(SK_ColorLTGRAY);
    button->setBackgroundColor(SK_ColorTRANSPARENT);
    button->setBackgroundHoverColor(core::Color(0,0,0,128));
}

void settingItem::draw(SkCanvas* canvas){
    SkPaint paint;
    paint.setColor(SK_ColorLTGRAY);
    font->drawText(canvas, name, namePoint, paint);
    icon->draw(canvas);
    button->onDraw(canvas);
}


settingWindow::settingWindow(int w, int h, const std::string& title) :
    Window(WindowType::SettingWindow, w, h, title) {
        core::Rect closeButtonRect{-50, 0, 50, 50, false ,true, false};
        auto closeImage = std::make_shared<SvgImage>(std::make_shared<core::Rect>(closeButtonRect), Icons::All.at("closeWindow"));
        auto closeButton = std::make_unique<window::ImageButton>(closeButtonRect, closeImage);
        closeButton->setOnClick([this]() {
            this->hide();
        });
        buttons["close"] = std::move(closeButton);
        core::Rect maxlizeButtonRect{-100, 0, 50, 50, false ,true, false};
        auto maxlizeImage = std::make_shared<SvgImage>(std::make_shared<core::Rect>(maxlizeButtonRect), Icons::All.at("maximize"));
        auto maxlizeButton = std::make_unique<window::ImageButton>(maxlizeButtonRect, maxlizeImage);
        maxlizeButton->setOnClick([this]() {
            glfwMaximizeWindow(this->window);
            buttons["maximize"]->setVisible(false);
            buttons["restore"]->setVisible(true);
        });
        buttons["maximize"] = std::move(maxlizeButton);
        core::Rect restoreButtonRect{-100, 0, 50, 50, false ,true, false};
        auto restoreImage = std::make_shared<SvgImage>(std::make_shared<core::Rect>(restoreButtonRect), Icons::All.at("restore"));
        auto restoreButton = std::make_unique<window::ImageButton>(restoreButtonRect, restoreImage);
        restoreButton->setOnClick([this]() {
            glfwRestoreWindow(this->window);
            buttons["restore"]->setVisible(false);
            buttons["maximize"]->setVisible(true);
        });
        restoreButton->setVisible(false);
        buttons["restore"] = std::move(restoreButton);
        core::Rect minimizeButtonRect{-150, 0, 50, 50, false ,true, false};
        auto minimizeImage = std::make_shared<SvgImage>(std::make_shared<core::Rect>(minimizeButtonRect), Icons::All.at("minimize"));
        auto minimizeButton = std::make_unique<window::ImageButton>(minimizeButtonRect, minimizeImage);
        minimizeButton->setOnClick([this]() {
            glfwIconifyWindow(this->window);
        });
        buttons["minimize"] = std::move(minimizeButton);
        this->settings["General"] = std::make_unique<std::vector<std::unique_ptr<settingItem>>>();
        this->settings["General"]->emplace_back(std::make_unique<settingItem>(0, LANG, &Config::getInstance().get(LANG), w, h));
        resize();
    }

void settingWindow::onDraw(SkCanvas* canvas) {
    SkPaint paint;
    paint.setColor(SK_ColorLTGRAY);
    SkPoint points[2] = {{0, 50}, {static_cast<SkScalar>(width), 50}};
    canvas->drawLine(points[0], points[1], paint);
    auto& items = settings["General"];
    for(auto& [name, button]: buttons){
        button->onDraw(canvas);
    }
    for(auto& item: *items){
        item->draw(canvas);
    }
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
    return Window::onMouseMove(x, y);
}

bool settingWindow::onMouseButton(int button_number, int action, int mods) {
    bool result = false;
    result |= Window::onMouseButton(button_number, action, mods);
    if(button_number == GLFW_MOUSE_BUTTON_LEFT){
        if(action == GLFW_PRESS){
            if(lastMouseY < titleBarHeight){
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
            result |= true;
            return result;
        }
    }
    return result;
}

bool settingWindow::onMouseScroll(float xoffset, float yoffset) {
    if(Window::onMouseScroll(xoffset, yoffset)) return true;
    return false;
}