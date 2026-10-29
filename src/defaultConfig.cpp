#include "base/config.h"

#include "base/hotkey.h"

static const std::unordered_map<std::string, std::string> defaultConfigItems = {
    {HOTKRY_SHOT_SCREEN, ""},
    {LANG, "zh_CN"},
    {TITLE_BAR_HEIGHT, "50"},
    {RECT_RADIUS, "20"},
};

namespace core
{
    void Config::setDefaultConfig()
    {
        bool missingKeys = true;
        for(const auto& [key, defaultValue]:defaultConfigItems){
            missingKeys |= setifno(key, ConfigItem(defaultValue));
        }
        if (missingKeys) {
            saveConfigFile();
        }
    }
}