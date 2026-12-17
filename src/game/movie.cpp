#include "common/graphics.h"
#include <string>
#include <algorithm>
#include <vector>
#include "xdk/hle.h"
#include "kernel/memory.h"
#include "core/log.h"
#include <cstring>
#include <string_view>
#include <initializer_list>

// Extend the original USA frontend and pause movies in guest memory.
// Record offsets below refer to the unrelocated BIGF entries checked at load.
// The APT loader resolves offsets and constant indices in place.
namespace {
struct Movie {
    uint8_t *data;
    uint32_t tail;
    uint32_t &word(unsigned offset) { return *reinterpret_cast<uint32_t *>(data + offset); }
    uint32_t alloc(unsigned size) {
        auto p = tail;
        tail += (size + 3) & ~3u;
        memset(data + p, 0, tail - p);
        return p;
    }
    uint32_t copy(unsigned src, unsigned len) {
        auto p = alloc(len);
        memcpy(data + p, data + src, len);
        return p;
    }
    uint32_t words(std::initializer_list<uint32_t> v) {
        auto p = alloc(unsigned(v.size()) * 4);
        memcpy(data + p, v.begin(), v.size() * 4);
        return p;
    }
    uint32_t str(const char *s) {
        auto p = alloc(unsigned(strlen(s)) + 1);
        strcpy(reinterpret_cast<char *>(data + p), s);
        return p;
    }
};
std::vector<std::string> strings(bool pause) {
    std::vector<std::string> result;
    const char *items[][14] = {
        {"FULLSCREEN", "BORDERLESS", "WINDOWED"},
        {"DESKTOP", "960x540", "1280x720", "1600x900", "1920x1080", "2560x1440", "3840x2160", "CUSTOM"},
        {"CUSTOM", "PERFORMANCE", "BALANCED", "QUALITY"},
        {"50%", "67%", "75%", "100%", "125%", "150%", "175%", "200%", "AA MODE"},
        {"OFF", "AMD FSR", "INTEL XeSS", "NVIDIA DLSS"},
        {"NATIVE", "QUALITY", "BALANCED", "PERFORMANCE", "-"},
        {"0%", "10%", "20%", "30%", "40%", "50%", "60%", "70%", "80%", "90%", "100%", "-"},
        {"ORIGINAL", "2x", "4x", "8x", "16x"},
        {"V-SYNC", "VRR", "OFF"},
        {"ON", "OFF"},
        {"ON", "OFF"},
        {"ON", "OFF"}};
    for (int i = 0; i < 12; i++) {
        std::string label = fs1::GraphicsLabel(i);
        result.push_back(label);
        for (auto item : items[i])
            if (item)
                result.push_back(pause ? std::string(item) : label + "   " + item);
    }
    return result;
}
struct Control {
    std::vector<std::string> options;
    uint32_t bank = 0;
    int chosen = -1;
    std::string shown[6];
    uint32_t begin = 0, end = 0, probe = 0, values = 0;
    uint32_t visible[14]{}, caption[6]{}, value[6]{}, focus[6]{};
    unsigned version[6]{}, stop[6]{}, method[6]{};
    bool pause = false;
};
Control controls[2];
enum Field { Visible, Root, Tab, This, Go, Up, Over, Text, Value, One, Yes, No, Empty, Stop, Base };
const char *fields[] = {"_visible", "_root", "_currentframe", "this",     "gotoAndPlay",
                        "up",       "over",  "displayText",   "valueText"};
// Emit Xbox APT bytecode. Action operands are aligned after each opcode.
// 96 Push, 1c GetVariable, 1d SetVariable, 4e GetMember, 52 CallMethod, 17 Pop.
struct Actions {
    Movie &a;
    uint32_t pc;
    Actions(Movie &m) : a(m), pc(a.alloc(512)) {}
    void emit(unsigned op) { a.data[pc++] = uint8_t(op); }
    void word(unsigned x) {
        pc = (pc + 3) & ~3u;
        a.word(pc) = x;
        pc += 4;
    }
    unsigned push(std::initializer_list<uint32_t> ids) {
        emit(0x96);
        word(unsigned(ids.size()));
        auto p = a.words(ids);
        word(p);
        return p;
    }
};
void constants(Movie &c, bool ig) {
    auto n = c.word(24);
    auto table = c.alloc((n + 512) * 8);
    memcpy(c.data + table, c.data + c.word(28), n * 8);
    c.word(28) = table;
    c.word(24) = n + 4;
    auto put = [&](unsigned i, unsigned type, unsigned value) {
        c.word(table + 8 * i) = type;
        c.word(table + 8 * i + 4) = value;
    };
    put(n, 1, c.str("GRAPHICS"));
    put(n + 1, 7, ig ? 107 : 108);
    put(n + 2, 8, 2);
    put(n + 3, 1, c.str("OPEN"));
    put(ig ? 31 : 51, 7, ig ? 6 : 7);
    unsigned base = n + 4;
    for (unsigned i = 0; i < One; ++i)
        put(base + i, 1, c.str(ig && i == Text ? "labelText" : fields[i]));
    put(base + One, 7, 1);
    put(base + Yes, 5, 1);
    put(base + No, 5, 0);
    put(base + Empty, 1, c.str(" "));
    put(base + Stop, 1, c.str("gotoAndStop"));
    auto next = base + Base;
    for (auto &text : strings(ig))
        put(next++, 1, c.str(text.c_str()));
    c.word(24) = next;
}
void movie(Movie &a, bool ig) {
    unsigned n = ig ? 630 : 273;
    auto first = ig ? 0x8e4 : 0x684;
    auto count = a.word(first), old = a.word(first + 4);
    auto list = a.alloc((count + 7) * 4);
    memcpy(a.data + list, a.data + old, count * 4);
    a.word(first) = count + 7;
    a.word(first + 4) = list;
    auto button = a.copy(ig ? 0xf78 : 0x2b88, 64);
    a.word(list + 4 * count) = button;
    a.word(button + 8) = ig ? 0x7d : 0x43;
    a.word(button + 52) = a.str(ig ? "r_6" : "r_7");
    *reinterpret_cast<float *>(a.data + button + 36) = ig ? 334.85f : 358.35f;
    auto init = a.copy(ig ? 0x4b20 : 0xf9b8, ig ? 112 : 28);
    if (ig) {
        auto pool = a.copy(0x4cec, 28);
        a.word(pool + 4) = n;
        a.word(pool + 20) = a.word(pool + 24) = n + 3;
        a.word(init + 8) = pool;
        for (int i = 12; i < 110; ++i) {
            if (a.data[init + i] == 0x96) {
                unsigned p = (init + i + 4) & ~3u;
                a.word(p + 4) = a.copy(a.word(p + 4), 4 * a.word(p));
                i = int(p + 7 - init);
            }
        }
    } else {
        a.word(init + 8) = a.words({117, n});
        a.word(init + 20) = a.words({119, 120});
    }
    auto events = a.words({0x200, 0, init});
    a.word(button + 60) = a.words({1, events});
    // Extend P0tabArray0 before DefaultButtons initialises the focus ring.
    auto script = ig ? 0x2d0c : 0xed20;
    auto insert = ig ? 0x2de8 : 0xee90;
    auto dst = a.copy(script, insert - script);
    auto p = a.words({1, ig ? 0x4198u : 0xf5c8u, 0x961c, 2, 0, 0x964f});
    a.copy(insert, 24);
    a.word(p + 4) = a.words({ig ? 29u : 49u});
    a.word(p + 16) = a.words({n + 1, n + 2});
    a.word(ig ? 0xe64 : 0x28bc) = dst;
    auto &ctrl = controls[ig];
    ctrl = {};
    ctrl.pause = ig;
    unsigned b = n + 4;
    for (int i = 0; i < 14; i++) {
        if (ig && i == 7)
            continue;
        int r = i - 8;
        unsigned obj;
        if (r >= 0) {
            obj = a.copy(button, 64);
            a.word(list + 4 * (count + 1 + r)) = obj;
            a.word(obj + 8) = 110 + r;
            a.word(obj + 52) = a.str(("pc" + std::to_string(r)).c_str());
            *reinterpret_cast<float *>(a.data + obj + 36) = (ig ? 152.2f : 151.15f) + r * (ig ? 30.45f : 29.6f);
        } else
            obj = i == (ig ? 6 : 7) ? button : (ig ? 0xf78 : 0x2ac8) + 64 * i;
        auto prev = a.word(a.word(obj + 60) + 4);
        auto pair = a.alloc(36);
        memcpy(a.data + pair, a.data + prev, 12);
        if (r >= 0) {
            // Each event is fixed up in place by the loader, so never alias scripts.
            auto cp = a.copy(init, ig ? 112 : 28);
            a.alloc(20);
            auto copyArgs = [&](unsigned off) {
                a.word(cp + off + 4) = a.copy(a.word(cp + off + 4), 4 * a.word(cp + off));
            };
            if (ig) {
                copyArgs(4);
                for (unsigned j = 12; j < 110; ++j)
                    if (a.data[cp + j] == 0x96) {
                        unsigned pos = (j + 4) & ~3u;
                        copyArgs(pos);
                        j = pos + 7;
                    }
            } else {
                copyArgs(4);
                copyArgs(16);
            }
            // Hide the clones during Initialize, before their first EnterFrame.
            auto last = cp + (ig ? 109 : 25);
            a.data[last] = 0x96;
            auto at = (last + 4) & ~3u;
            a.word(at) = 2;
            a.word(at + 4) = a.words({b + Visible, b + No});
            a.data[at + 8] = 0x1d;
            // Avoid flashing the template caption when switching selection.
            a.word(a.word(cp + 8) + 4) = b + Empty;
            a.word(pair + 8) = cp;
        }
        a.word(obj + 60) = a.words({i == 0 ? 3u : 2u, pair});
        if (i == 0) {
            ctrl.options = strings(ig);
            unsigned size = unsigned(ctrl.options.size()) + Base;
            // The loader fixes the operands into AptValue pointers. Keep the
            // pool in a dormant clip event. Even if dispatched it uses one slot.
            auto bank = a.alloc(size * 12 + 4);
            auto ids = a.alloc(4 * size);
            for (unsigned j = 0; j < size; j++) {
                auto p = bank + j * 12;
                a.word(ids + j * 4) = b + j;
                a.word(p) = j ? 0x9617 : 0x96;
                a.word(p + 4) = 1;
                a.word(p + 8) = ids + j * 4;
                a.word(p + 12) = 0x17;
            }
            a.word(pair + 24) = 0x1000;
            a.word(pair + 32) = bank;
            ctrl.bank = ids;
        }
        a.word(pair + 12) = 2;
        Actions as(a);
        a.word(pair + 20) = as.pc;
        if (obj == button) {
            as.push({b + This});
            as.emit(0x1c);
            as.push({b + Tab});
            as.emit(0x4e);
            ctrl.probe = as.pc;
            as.push({b + One});
            as.emit(0x17);
            as.emit(0x17);
        }
        ctrl.visible[i] = as.pc;
        as.push({b + Visible, r < 0 ? b + Yes : b + No});
        as.emit(0x1d);
        if (r >= 0) {
            ctrl.focus[r] = as.pc;
            as.push({b + Up, b + One, b + This});
            as.emit(0x1c);
            ctrl.method[r] = as.pc;
            as.push({b + Go});
            as.emit(0x52);
            as.emit(0x17);
            ctrl.caption[r] = as.pc;
            as.push({b + Text, b + Base + unsigned(r)});
            as.emit(0x1d);
            if (ig) {
                ctrl.value[r] = as.pc;
                as.push({b + Value, n + 3});
                as.emit(0x1d);
            }
        }
        if (r >= 0)
            ctrl.stop[r] = as.pc;
        as.emit(0);
    }
}
} // namespace

X86_EXTERN_FUNC(__imp__sub_00162CA4);
X86_FUNC(sub_00162CA4) {
    auto caller = X86_MEM32(ctx.esp), name = X86_MEM32(ctx.esp + 8), archive = X86_MEM32(ctx.esp + 4);
    __imp__sub_00162CA4(ctx, base);
    if (!ctx.eax || !archive || !name || (caller != 0x8b2e8 && caller != 0x8b337))
        return;
    std::string_view path(X86_PTR(char, name));
    bool ig = path.starts_with("f_INGAME_i_0500");
    if (!ig && !path.starts_with("f_MAIN_i_0300"))
        return;
    bool apt = caller == 0x8b2e8;
    // Only extend the supported USA APT/constant pairs. A modified archive
    // must keep its own list and actions. Validate both before redirecting either.
    static uint32_t pool[2][2]{};
    static uint32_t owner[2]{};
    if (apt) {
        owner[ig] = 0;
        auto readBE = [&](uint32_t addr) {
            return (uint32_t(X86_MEM8(addr)) << 24) | (uint32_t(X86_MEM8(addr + 1)) << 16) |
                   (uint32_t(X86_MEM8(addr + 2)) << 8) | X86_MEM8(addr + 3);
        };
        auto hash = [&](uint32_t addr, unsigned len) {
            uint32_t h = 2166136261u;
            for (unsigned i = 0; i < len; i++)
                h = (h ^ X86_MEM8(addr + i)) * 16777619u;
            return h;
        };
        auto next = archive + 24 + uint32_t(path.size()) + 1;
        if (X86_MEM32(archive) != 0x46474942 || X86_MEM32(archive + 4) < 70000 ||
            readBE(archive + 16) + archive != ctx.eax || readBE(archive + 20) != (ig ? 19972u : 64228u) ||
            readBE(next + 4) != (ig ? 7232u : 3472u) || readBE(next) > X86_MEM32(archive + 4) - readBE(next + 4) ||
            hash(ctx.eax, readBE(archive + 20)) != (ig ? 0xfb4f4c09u : 0x1532a2fdu) ||
            hash(archive + readBE(next), readBE(next + 4)) != (ig ? 0x9a4b6a2eu : 0x12576f38u))
            return;
        for (auto &ptr : pool[ig])
            if (!ptr)
                ptr = mem::AllocSystem(0x20000);
        if (!pool[ig][0] || !pool[ig][1])
            return;
        owner[ig] = archive;
    }
    if (owner[ig] != archive)
        return;
    auto out = pool[ig][apt];
    auto len = apt ? (ig ? 19972 : 64228) : (ig ? 7232 : 3472);
    Movie m{X86_PTR(uint8_t, out), unsigned(len)};
    memcpy(m.data, X86_PTR(uint8_t, ctx.eax), len);
    LOGR("FS1: native graphics options loaded for %s", path.data());
    if (apt)
        movie(m, ig);
    else
        constants(m, ig);
    if (apt) {
        auto &ctl = controls[ig];
        ctl.begin = out;
        ctl.end = out + m.tail;
    }
    ctx.eax = out;
}
X86_EXTERN_FUNC(__imp__sub_001DC450);
X86_FUNC(sub_001DC450) {
    auto vm = X86_MEM32(ctx.esp + 4), pos = X86_MEM32(X86_MEM32(ctx.esp + 8)) - 1;
    for (auto &c : controls)
        if (pos >= c.begin && pos < c.end) {
            auto id = pos - c.begin;
            if (id == c.probe) {
                auto sp = X86_MEM32(vm);
                auto top = X86_MEM32(X86_MEM32(vm + 8) + sp * 4 - 4);
                float f;
                memcpy(&f, X86_PTR(uint8_t, top + 8), 4);
                fs1::NativeFocus(f >= (c.pause ? 6.f : 7.f));
            }
            auto get = [&](unsigned idx) { return X86_MEM32(c.begin + c.bank + 4 * idx); };
            auto args = X86_MEM32(((pos + 4) & ~3u) + 4);
            // The movie owns its resolved operands and releases them on unload.
            // Borrow alternatives for one Push only, retaining the original references.
            uint32_t slot = 0, saved = 0;
            auto borrow = [&](uint32_t dst, unsigned index) {
                slot = dst;
                saved = X86_MEM32(dst);
                X86_MEM32(dst) = get(index);
            };
            for (int i = 0; i < 14; i++)
                if (id == c.visible[i]) {
                    if (i == 0)
                        c.chosen = fs1::GraphicsState(c.shown);
                    borrow(args + 4, (i < 8) == (c.chosen < 0) ? Yes : No);
                }
            for (int i = 0; i < 6; ++i) {
                if (id == c.focus[i]) {
                    if (c.chosen < 0) {
                        X86_MEM32(X86_MEM32(ctx.esp + 8)) = c.begin + c.stop[i];
                        c.version[i] = 0;
                        ctx.esp += 4;
                        return;
                    }
                    unsigned state = c.chosen % 6 == i ? Over : Up;
                    if (c.version[i] == state) {
                        X86_MEM32(X86_MEM32(ctx.esp + 8)) = c.begin + c.caption[i];
                        ctx.esp += 4;
                        return;
                    }
                    c.version[i] = state;
                    borrow(args, state);
                }
                if (id == c.method[i]) {
                    borrow(args, c.version[i] == Over ? Go : Stop);
                }
                if (id == c.caption[i] || id == c.value[i]) {
                    std::string label = fs1::GraphicsLabel((c.chosen < 6 ? 0 : 6) + i);
                    auto text = c.pause ? (id == c.caption[i] ? label : c.shown[i]) : label + "   " + c.shown[i];
                    auto it = std::find(c.options.begin(), c.options.end(), text);
                    if (it == c.options.end())
                        it = std::find(c.options.begin(), c.options.end(),
                                       c.pause ? "CUSTOM" : label + "   CUSTOM");
                    borrow(args + 4, it == c.options.end() ? Empty : Base + unsigned(it - c.options.begin()));
                }
            }
            __imp__sub_001DC450(ctx, base);
            if (slot)
                X86_MEM32(slot) = saved;
            return;
        }
    __imp__sub_001DC450(ctx, base);
}
