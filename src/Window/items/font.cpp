#include "Window/Items/font.h"

#include "base/log.h"

#include <core/SkCanvas.h>
#include <core/SkFontMgr.h>
#include <core/SkFont.h>
#include <core/SkFontMetrics.h>
#include <ports/SkFontMgr_empty.h>

#include <algorithm>

using namespace core;

namespace {

// 按 UTF-8 码点切分：中文/emoji 由多个字节组成，逐字节遍历会把它切成半个字符
std::vector<std::string> splitUtf8(const std::string& text) {
    std::vector<std::string> chars;
    for (size_t i = 0; i < text.size();) {
        const unsigned char lead = static_cast<unsigned char>(text[i]);
        size_t length = 1;
        if ((lead & 0xE0) == 0xC0)      length = 2;
        else if ((lead & 0xF0) == 0xE0) length = 3;
        else if ((lead & 0xF8) == 0xF0) length = 4;
        if (i + length > text.size()) length = 1;   // 结尾不完整就按单字节处理，至少不越界
        chars.push_back(text.substr(i, length));
        i += length;
    }
    return chars;
}

// 一行/一字的排版宽度：要的是 advance，不是紧致字形框，否则对齐会偏
struct runMetrics {
    float advance = 0;
    SkRect bounds{};   // 紧致字形框，相对基线原点
};

runMetrics measureRun(const SkFont& font, const std::string& text) {
    runMetrics metrics;
    if (text.empty()) return metrics;
    metrics.advance = static_cast<float>(
        font.measureText(text.c_str(), text.size(), SkTextEncoding::kUTF8, &metrics.bounds));
    return metrics;
}

float advanceOf(const SkFont& font, const std::string& text) {
    return measureRun(font, text).advance;
}

// 竖排里一个格子：一个字和它的度量
struct glyphRun {
    std::string text;
    runMetrics run;
};

// 只按 '\n' 切行：'\n' 不会出现在多字节序列里，所以按字节找是安全的
std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string current;
    for (const char c : text) {
        if (c == '\n') {
            lines.push_back(current);
            current.clear();
            continue;
        }
        current += c;
    }
    lines.push_back(current);
    return lines;
}

struct wrapResult {
    std::vector<std::string> lines;
    bool truncated = false;   // 有没有内容因为放不下被丢掉
};

// 贪心换行：横排按宽度断成一行一行，竖排按高度断成一列一列。
// 每一项都是完整的 UTF-8 串，换行符强制断开。
wrapResult wrapText(const std::string& text, const SkFont& font, float limit, float lineHeight,
                    int maxLines, bool vertical) {
    wrapResult result;
    const std::vector<std::string> chars = splitUtf8(text);
    // 候选串的排版长度：竖排按格子数算，横排实测 advance
    auto lengthOf = [&](const std::string& line, size_t cells) -> float {
        if (vertical) return static_cast<float>(cells) * lineHeight;
        return advanceOf(font, line);
    };

    std::string current;
    size_t cells = 0;
    for (size_t i = 0; i < chars.size(); ++i) {
        const std::string& ch = chars[i];
        if (ch == "\n") {
            result.lines.push_back(current);
            current.clear();
            cells = 0;
            if (result.lines.size() >= static_cast<size_t>(maxLines) && i + 1 < chars.size()) {
                result.truncated = true;
                return result;
            }
            continue;
        }
        // 放不下就换行；单个字自己就超长时让它独占一行，不然会一直断不下去
        if (!current.empty() && lengthOf(current + ch, cells + 1) > limit) {
            result.lines.push_back(current);
            current.clear();
            cells = 0;
            if (result.lines.size() >= static_cast<size_t>(maxLines)) {
                result.truncated = i + 1 < chars.size();
                return result;
            }
        }
        current += ch;
        ++cells;
    }

    if (!current.empty() || result.lines.empty()) {
        if (result.lines.size() >= static_cast<size_t>(maxLines)) {
            result.truncated = true;   // 末尾这一行已经没位置了
        } else {
            result.lines.push_back(current);
        }
    }
    return result;
}

// 末行/末列放不下就逐字删到放得下，再补省略号
void shrinkLineToFit(std::string& line, float limit, bool vertical, const SkFont& font, float lineHeight) {
    // 竖排按码点拆格子，省略号必须只占一格，所以用单码点的 "…" 而不是三个点
    const std::string tail = vertical ? "…" : "...";
    const std::vector<std::string> chars = splitUtf8(line);
    std::string kept;
    for (size_t i = 0; i < chars.size(); ++i) {
        const std::string candidate = kept + chars[i] + tail;
        // 竖排：已保留 i 个字 + 当前这个 + 省略号那一格
        const float length = vertical ? static_cast<float>(i + 2) * lineHeight : advanceOf(font, candidate);
        if (length > limit) break;
        kept += chars[i];
    }
    line = kept + tail;
}

}  // namespace


bool core::Font::loadFromFile(const std::string& path, SkScalar size) {
    auto fontMgr = SkFontMgr_New_Custom_Empty();
    auto typeface = fontMgr ? fontMgr->makeFromFile(path.c_str()) : nullptr;
    Log.level(Level::INFO) << "Loading font from file: " << path << " with size: " << size << op::endl;
    if (!typeface) {
        Log.level(Level::ERROR) << "Failed to load font from file: " << path << " with size: " << size << op::endl;
        return false;
    }
    skFont = std::make_unique<SkFont>();
    skFont->setTypeface(typeface);
    skFont->setSize(size);
    return true;
}

SkFont Font::scaledFont(float scale) const {
    SkFont font = *skFont;
    if (scale != 1.0f) {
        font.setSize(skFont->getSize() * scale);
    }
    return font;
}

void Font::drawText(SkCanvas* canvas, const std::string& text, core::Point point, const SkPaint& paint,
                    float scale, TextMode mode) {
    if (text.empty() || scale <= 0.0f) {
        return;
    }
    const SkFont font = scaledFont(scale);

    if (!hasMode(mode, TextMode::Vertical)) {
        // point 就是基线原点
        canvas->drawSimpleText(text.c_str(), text.size(), SkTextEncoding::kUTF8,
                               point.getX(), point.getY(), font, paint);
        return;
    }

    // 竖排：point 是这一列的左边缘，逐字往下排
    SkFontMetrics metrics{};
    font.getMetrics(&metrics);
    const float lineHeight = std::max(metrics.fDescent - metrics.fAscent + metrics.fLeading, 1.0f);
    float y = point.getY();
    for (const std::string& ch : splitUtf8(text)) {
        if (ch == "\n") continue;
        canvas->drawSimpleText(ch.c_str(), ch.size(), SkTextEncoding::kUTF8, point.getX(), y, font, paint);
        y += lineHeight;
    }
}

void Font::drawText(SkCanvas* canvas, const std::string& text, core::Rect rect, const SkPaint& paint,
                    float scale, TextMode mode, TextAlign align) {
    if (text.empty() || rect.getWidth() <= 0 || rect.getHeight() <= 0 || scale <= 0.0f) {
        return;
    }

    const bool vertical = hasMode(mode, TextMode::Vertical);
    const bool fit = hasMode(mode, TextMode::Fit);

    // Fit：再乘一个刚好填满矩形的倍数（scale 传默认的 1 就是填满）
    if (fit) {
        const textMetrics base = vertical ? measureTextVertical(text, scale) : measureText(text, scale);
        const float fitX = base.width > 0 ? rect.getWidth() / base.width : 1.0f;
        const float fitY = base.height > 0 ? rect.getHeight() / base.height : 1.0f;
        scale *= std::min(fitX, fitY);
    }

    const SkFont font = scaledFont(scale);
    SkFontMetrics metrics{};
    font.getMetrics(&metrics);
    const float lineHeight = std::max(metrics.fDescent - metrics.fAscent + metrics.fLeading, 1.0f);

    // 排版方向上的可用长度：横排是宽度，竖排是高度
    const float limit = vertical ? rect.getHeight() : rect.getWidth();
    // 另一个方向上的格宽：竖排取最宽的字，横排就是行高
    const float cellWidth = vertical
        ? std::max(measureTextVertical(text, scale).width, 1.0f)
        : lineHeight;
    // 另一个方向上最多摆几行/几列
    const int maxLines = std::max(1, static_cast<int>((vertical ? rect.getWidth() : rect.getHeight()) / cellWidth));

    std::vector<std::string> lines;
    if (hasMode(mode, TextMode::Wrap) && !fit) {
        wrapResult wrapped = wrapText(text, font, limit, lineHeight, maxLines, vertical);
        lines = std::move(wrapped.lines);
        if (wrapped.truncated && !lines.empty()) {
            shrinkLineToFit(lines.back(), limit, vertical, font, lineHeight);
        }
    } else {
        // 不换行时换行符仍然生效，只是不裁剪行数
        lines = splitLines(text);
    }

    drawLines(canvas, lines, rect, font, paint, vertical, align);
}

void Font::drawLines(SkCanvas* canvas, const std::vector<std::string>& lines, const core::Rect& rect,
                     const SkFont& font, const SkPaint& paint, bool vertical, TextAlign align) {
    if (lines.empty()) {
        return;
    }

    SkFontMetrics metrics{};
    font.getMetrics(&metrics);
    const float lineHeight = std::max(metrics.fDescent - metrics.fAscent + metrics.fLeading, 1.0f);

    if (!vertical) {
        // 横排：每行各自按 HAlign 摆（按 advance 宽度，多行才好对齐），
        // 整块按 VAlign 上下贴边（按墨迹，免得字体行高里的留白把文字推离边）
        std::vector<runMetrics> runs(lines.size());
        float inkTop = 0;       // 相对首行基线
        float inkBottom = 0;
        bool hasInk = false;
        for (size_t i = 0; i < lines.size(); ++i) {
            runs[i] = measureRun(font, lines[i]);
            if (lines[i].empty()) continue;   // 空行没有墨迹，但照样占一行
            const float offset = static_cast<float>(i) * lineHeight;
            if (!hasInk) {
                inkTop = offset + runs[i].bounds.top();
                inkBottom = offset + runs[i].bounds.bottom();
                hasInk = true;
                continue;
            }
            inkTop = std::min(inkTop, offset + runs[i].bounds.top());
            inkBottom = std::max(inkBottom, offset + runs[i].bounds.bottom());
        }
        if (!hasInk) {
            return;
        }

        float firstBaseline = rect.getY() - inkTop;   // VAlign::Top：墨迹顶贴矩形顶
        if (align.v == VAlign::Middle) {
            firstBaseline = rect.getY() + (rect.getHeight() - (inkBottom - inkTop)) / 2 - inkTop;
        } else if (align.v == VAlign::Bottom) {
            firstBaseline = rect.getEY() - inkBottom;
        }

        for (size_t i = 0; i < lines.size(); ++i) {
            float x = rect.getX();
            if (align.h == HAlign::Center) {
                x = rect.getX() + (rect.getWidth() - runs[i].advance) / 2;
            } else if (align.h == HAlign::Right) {
                x = rect.getEX() - runs[i].advance;
            }
            canvas->drawSimpleText(lines[i].c_str(), lines[i].size(), SkTextEncoding::kUTF8,
                                   x, firstBaseline + static_cast<float>(i) * lineHeight, font, paint);
        }
        return;
    }

    // 竖排：一列一列往下堆字，列宽取该列最宽的字，每个字在列内居中
    std::vector<float> columnWidths(lines.size(), 0.0f);
    std::vector<std::vector<glyphRun>> columns(lines.size());
    float blockWidth = 0;
    float inkTop = 0;       // 相对 blockTop：字顶相对基线的偏移要减掉 ascent
    float inkBottom = 0;
    bool hasInk = false;
    for (size_t i = 0; i < lines.size(); ++i) {
        const std::vector<std::string> chars = splitUtf8(lines[i]);
        columns[i].reserve(chars.size());
        for (size_t j = 0; j < chars.size(); ++j) {
            glyphRun glyph;
            glyph.text = chars[j];
            glyph.run = measureRun(font, glyph.text);
            columns[i].push_back(glyph);
            columnWidths[i] = std::max(columnWidths[i], glyph.run.advance);
            const float offset = static_cast<float>(j) * lineHeight - metrics.fAscent;
            if (!hasInk) {
                inkTop = offset + glyph.run.bounds.top();
                inkBottom = offset + glyph.run.bounds.bottom();
                hasInk = true;
                continue;
            }
            inkTop = std::min(inkTop, offset + glyph.run.bounds.top());
            inkBottom = std::max(inkBottom, offset + glyph.run.bounds.bottom());
        }
        blockWidth += columnWidths[i];
    }
    if (!hasInk) {
        return;
    }

    float columnLeft = rect.getX();
    if (align.h == HAlign::Center) {
        columnLeft = rect.getX() + (rect.getWidth() - blockWidth) / 2;
    } else if (align.h == HAlign::Right) {
        columnLeft = rect.getEX() - blockWidth;
    }

    float blockTop = rect.getY() - inkTop;   // VAlign::Top：墨迹顶贴矩形顶
    if (align.v == VAlign::Middle) {
        blockTop = rect.getY() + (rect.getHeight() - (inkBottom - inkTop)) / 2 - inkTop;
    } else if (align.v == VAlign::Bottom) {
        blockTop = rect.getEY() - inkBottom;
    }

    for (size_t i = 0; i < lines.size(); ++i) {
        for (size_t j = 0; j < columns[i].size(); ++j) {
            const glyphRun& glyph = columns[i][j];
            const float x = columnLeft + (columnWidths[i] - glyph.run.advance) / 2;
            const float baseline = blockTop + static_cast<float>(j) * lineHeight - metrics.fAscent;
            canvas->drawSimpleText(glyph.text.c_str(), glyph.text.size(), SkTextEncoding::kUTF8,
                                   x, baseline, font, paint);
        }
        columnLeft += columnWidths[i];
    }
}

textMetrics Font::measureText(const std::string& text, float scale) {
    const SkFont font = scaledFont(scale);
    SkFontMetrics metrics{};
    font.getMetrics(&metrics);
    const float lineHeight = metrics.fDescent - metrics.fAscent + metrics.fLeading;
    return { advanceOf(font, text), lineHeight, lineHeight, metrics.fAscent, metrics.fDescent };
}

textMetrics Font::measureTextVertical(const std::string& text, float scale) {
    const SkFont font = scaledFont(scale);
    SkFontMetrics metrics{};
    font.getMetrics(&metrics);
    const float lineHeight = metrics.fDescent - metrics.fAscent + metrics.fLeading;

    float width = 0;
    float height = 0;
    for (const std::string& ch : splitUtf8(text)) {
        if (ch == "\n") continue;
        width = std::max(width, advanceOf(font, ch));
        height += lineHeight;
    }
    return { width, height, lineHeight, metrics.fAscent, metrics.fDescent };
}
