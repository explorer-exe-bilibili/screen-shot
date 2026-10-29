#include "Window/settingWindow.h"

#include "base/log.h"
#include "base/base.h"
#include "base/lang.h"
#include "base/config.h"
#include "icons.h"

#include "Window/Items/button.h"

#include <memory>

using namespace window;
using namespace core;

std::unique_ptr<core::Font> settingItem::font = nullptr;

// 配置项没有配图标时回退一个，避免 Icons::All.at() 抛 out_of_range 把窗口构造打断
static const char* iconFor(const std::string& name){
    auto it = Icons::All.find(name);
    return it != Icons::All.end() ? it->second : Icons::All.at("Fixed");
}

settingItem::settingItem(const core::Viewport& viewport, int number, const std::string& ConfigName,ConfigItem* value, settingItemType type)
    :number(number),value(value),configName(ConfigName),type(type){
    if(!font){
        font = std::make_unique<core::Font>();
        std::string fontPath = core::appPath+"/files/fonts/text.ttf";
        font->loadFromFile(fontPath, 24);
    }
    // 这里的 viewport 是内容区：y 从标题栏下沿算起，不用自己加标题栏高度
    float y=0.1f*number+0.05f;
    name = core::lang("setting."+ConfigName);
    icon = std::make_unique<window::SvgImage>();
    icon->init(std::make_shared<core::Rect>(viewport, 0.05f, y, 0.1f, 0.06f), iconFor(ConfigName));
    // 整行占位：滚动范围靠它算，所以要覆盖到这一行的下沿
    rect = core::Rect(viewport, 0.0f, y-0.01f, 0.98f, 0.08f);

    nameRect = core::Rect(viewport, 0.13f, y, 0.5f, 0.06f);
    button = std::make_unique<window::TextButton>(value->toString(), font.get(), core::Color(200,200,200));
    Log.level(Level::INFO) << "settingItem: " << name << " value: " << value->toString() << op::endl;
    button->setRect(core::Rect(viewport, 0.7f, y, 0.25f, 0.06f));
    button->setBorderColor(SK_ColorLTGRAY);
    button->setBackgroundColor(SK_ColorTRANSPARENT);
    button->setBackgroundHoverColor(core::Color(0,0,0,128));
    button->setBorderRadius(core::Config::getInstance().get(RECT_RADIUS).toDouble());
    setButtonAction();
}

void settingItem::draw(SkCanvas* canvas){
    SkPaint paint;
    static const float radius = core::Config::getInstance().get(RECT_RADIUS).toDouble();
    paint.setStyle(SkPaint::kStroke_Style);
    paint.setStrokeWidth(1.0f);
    paint.setColor(0xAAAAAAAA);
    canvas->drawRoundRect(rect, radius, radius, paint);
    paint.setStyle(SkPaint::kFill_Style);
    paint.setColor(SK_ColorLTGRAY);
    // 原来的 drawTextFill：缩放字号填满 nameRect，水平垂直都居中
    font->drawText(canvas, name, nameRect, paint, 1.0f, TextMode::Fit, { HAlign::Left, VAlign::Middle });
    icon->draw(canvas);
    button->onDraw(canvas);
}

void settingItem::setButtonAction(){
    switch(type){
        case settingItemType::LangSwitcher:
            button->setOnClick([this](){
                auto next=core::Lang::getInstance()->getNextLangType();
                value->setValue(core::Lang::langType2String(next));
                button->setText(value->toString());
                Log.level(Level::INFO) << "settingItem: " << name << " clicked, value: " << value->toString() << op::endl;
            });
            break;
        case settingItemType::Text:
            button->setOnClick([this](){
                Log.level(Level::INFO) << "settingItem: " << name << " clicked, value: " << value->toString() << op::endl;
            });
            break;
    }
}