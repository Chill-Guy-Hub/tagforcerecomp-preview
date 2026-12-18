#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>
#include "text_input.h"

namespace linux_overlay {
struct Glyph {
    int w=0, h=0, left=0, top=0, adv=0;
    std::vector<uint8_t> a8;
};
const Glyph& glyph(uint32_t code, int size);
bool multiline();

inline int atlas_ascent(int ascent, int descent) {
    return std::clamp(ascent, 1, 21 - std::clamp(descent, 1, 20));
}

struct FrameCycle {
    int speed = 1, phase = 0;
    int64_t tick = 0, refresh = 0;
    int next_speed() const {
        for (int n : {2, 4, 8, 16}) if (speed < n) return n;
        return 1;
    }
    void set(int n) {
        speed = std::clamp(n, 1, 16);
        phase = 0;
        tick = refresh = 0;
    }
    // Distribute simulation work across each display interval. Drop old
    // deadlines after a stall instead of replaying the accumulated debt.
    int64_t schedule(int64_t now, int64_t interval) {
        const auto step = interval / speed;
        if (!tick || now > tick + interval) tick = now;
        tick += step;
        return tick;
    }
    bool present(bool typing, int64_t now, int64_t interval) {
        if (!refresh) refresh = now + interval - interval / speed;
        if (!typing && ++phase < speed && now < refresh) return false;
        phase = 0;
        refresh = now >= refresh + interval || now < refresh ? now + interval : refresh + interval;
        return true;
    }
};

struct Canvas {
    uint32_t* rgb;
    void rect(int x, int y, int w, int h, uint32_t color) {
        for (int row = y; row < y+h; ++row)
            std::fill_n(rgb + row*480 + x, w, color);
    }
    int label(const std::wstring& s, int x, int baseline, int size, int right, uint32_t color) {
        const int left = x;
        for (auto ch : s) {
            const auto& g = glyph(ch, size);
            if (x + g.adv > right) break;
            for (int j=0; j<g.h; ++j) for (int i=0; i<g.w; ++i) {
                int px=x+g.left+i, py=baseline-g.top+j;
                if (px<left || px>=right || py<0 || py>=272) continue;
                auto& dst=rgb[py*480+px];
                int a=g.a8[j*g.w+i];
                auto mix=[&](int bit) {
                    return (((color>>bit & 255)*a + (dst>>bit & 255)*(255-a))/255)<<bit;
                };
                dst=mix(16)|mix(8)|mix(0);
            }
            x+=g.adv;
        }
        return x;
    }
    void draw(int speed) {
        std::wstring value, prompt;
        int limit;
        bool caret;
        if (!text_input_live(&value,&caret,&prompt,&limit)) {
            if (speed>1) {
                rect(406,9,64,22,0x10243a);
                label(L">> "+std::to_wstring(speed)+L"x",411,24,12,470,0x79f6dc);
            }
            return;
        }
        for (int i=0; i<480*272; ++i) rgb[i]=(rgb[i]>>2)&0x3f3f3f;
        rect(40,70,400,132,0x152338);
        rect(40,70,400,3,0x68e4ce);
        label(prompt.empty()?L"Text input":prompt,56,98,15,424,0xf1f6fc);
        rect(55,109,370,52,0x091323);
        rect(55,160,370,1,0x68e4ce);
        // Keep the end of the current line and caret in view.
        size_t start=value.size();
        int width=0;
        while (start && value[start-1]!=L'\n') {
            width+=glyph(value[start-1],18).adv;
            if (width>342) break;
            --start;
        }
        int end=label(value.substr(start),66,142,18,411,0xffffff);
        if (caret) rect(end+1,125,2,21,0x68e4ce);
        label(multiline()?L"Ctrl+Enter  OK     Esc  Cancel":L"Enter  OK     Esc  Cancel",
              56,185,12,329,0xc0d0e4);
        if (limit>0) label(std::to_wstring(value.size())+L" / "+std::to_wstring(limit),
                           335,185,12,426,0x79f6dc);
    }
};
}
