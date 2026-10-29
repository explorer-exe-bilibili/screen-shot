#pragma once

#include <core/SkCanvas.h>
#include <core/SkFont.h>
#include "base/rect.h"

#include <memory>
#include <string>
#include <vector>

namespace core{
    struct textMetrics {
        float width = 0;        // 横排：一行文字的 advance 宽度（含行尾空白）；竖排：最宽的一列
        float height = 0;       // 横排：一行行高；竖排：整列总高
        float lineHeight = 0;   // 单行/单字占的高度 = descent - ascent + leading
        float ascent = 0;       // 基线以上，负值
        float descent = 0;      // 基线以下，正值
    };

    // 文本在矩形里的对齐方式，两个方向正交组合。
    // 横排：h 按 advance 宽度贴边（每行各自对齐，多行才整齐）；
    // 竖排：h 对齐整块列，单字在列内居中；
    // v 按墨迹（紧致字形框）贴边，避免字体行高里的留白把文字推离矩形边。
    enum class HAlign { Left, Center, Right };
    enum class VAlign { Top, Middle, Bottom };

    struct TextAlign {
        HAlign h = HAlign::Left;
        VAlign v = VAlign::Top;
    };

    // 排版开关，可以 | 组合：
    //   None                单行；point 重载下 point 就是基线原点
    //   Wrap                按矩形换行，行数放不下时在末行加省略号
    //   Vertical            逐字竖排，换行即换列
    //   Wrap | Vertical     竖排 + 按矩形高度分列
    //   Fit                 缩放字号让文本正好填满矩形；和 Wrap 冲突时以 Fit 为准
    enum class TextMode {
        None     = 0,
        Wrap     = 1 << 0,
        Vertical = 1 << 1,
        Fit      = 1 << 2,
    };

    constexpr TextMode operator|(TextMode a, TextMode b) {
        return static_cast<TextMode>(static_cast<int>(a) | static_cast<int>(b));
    }
    constexpr TextMode operator&(TextMode a, TextMode b) {
        return static_cast<TextMode>(static_cast<int>(a) & static_cast<int>(b));
    }
    constexpr bool hasMode(TextMode mode, TextMode flag) {
        return (static_cast<int>(mode) & static_cast<int>(flag)) != 0;
    }

    class Font{
        std::unique_ptr<SkFont> skFont;

        // 取缩放后的字体：测量和绘制都用它，免得两处字号不一致
        SkFont scaledFont(float scale) const;
        // lines 里横排是一行、竖排是一列，按 align 把它们摆进 rect
        void drawLines(SkCanvas* canvas, const std::vector<std::string>& lines, const core::Rect& rect,
                       const SkFont& font, const SkPaint& paint, bool vertical, TextAlign align);
    public:
        Font() : skFont(std::make_unique<SkFont>()) {}
        Font(const SkFont& font) : skFont(std::make_unique<SkFont>(font)) {}
        Font(const std::string& path, SkScalar size) : skFont(std::make_unique<SkFont>()) { loadFromFile(path, size); }
        Font(sk_sp<SkTypeface> typeface, SkScalar size) : skFont(std::make_unique<SkFont>(typeface, size)) {}
        Font(sk_sp<SkTypeface> typeface) : skFont(std::make_unique<SkFont>(typeface)) {}
        Font(sk_sp<SkTypeface> typeface, SkScalar size, SkScalar scaleX, SkScalar skewX) : skFont(std::make_unique<SkFont>(typeface, size, scaleX, skewX)) {}
        bool loadFromFile(const std::string& path, SkScalar size);
        operator const SkFont&() const {
            return *skFont.get();
        }
        int getSize() const { return skFont->getSize(); }
        void setSize(SkScalar size) { skFont->setSize(size); }

        // point 是基线原点；mode 只有 Vertical 有意义（这时 point 变成列的左边缘，逐字往下排）
        void drawText(SkCanvas* canvas, const std::string& text, core::Point point, const SkPaint& paint,
                      float scale=1.0f, TextMode mode=TextMode::None);
        // 在 rect 里排版：mode 决定换行/竖排/缩放，align 决定贴矩形的哪条边
        void drawText(SkCanvas* canvas, const std::string& text, core::Rect rect, const SkPaint& paint,
                      float scale=1.0f, TextMode mode=TextMode::None, TextAlign align={});

        textMetrics measureText(const std::string& text, float scale=1.0f);
        textMetrics measureTextVertical(const std::string& text, float scale=1.0f);
    };
}
