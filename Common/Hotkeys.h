#pragma once

#include <Windows.h>

#include <bitset>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>

#include <Keys.h>
#include <GWCA/Managers/MemoryMgr.h>

#include <imgui.h>

namespace Hotkeys {
    struct Hotkey {
        long key = 0;
        long modifier = 0;
        bool operator==(const Hotkey&) const = default;
    };

    inline std::string Describe(const Hotkey& hotkey)
    {
        char description[256];
        ModKeyName(description, sizeof(description), hotkey.modifier, hotkey.key);
        return description;
    }

    inline long CurrentModifier()
    {
        long modifier = 0;
        if (GetKeyState(VK_CONTROL) < 0) {
            modifier |= ModKey_Control;
        }
        if (GetKeyState(VK_SHIFT) < 0) {
            modifier |= ModKey_Shift;
        }
        if (GetKeyState(VK_MENU) < 0) {
            modifier |= ModKey_Alt;
        }
        return modifier;
    }

    inline std::optional<long> MouseButtonKey(const WPARAM wparam)
    {
        if (LOWORD(wparam) & MK_XBUTTON2) {
            return VK_XBUTTON2;
        }
        if (LOWORD(wparam) & MK_XBUTTON1) {
            return VK_XBUTTON1;
        }
        if (LOWORD(wparam) & MK_MBUTTON) {
            return VK_MBUTTON;
        }
        return std::nullopt;
    }

    inline std::optional<long> PressedKey(const UINT message, const WPARAM wparam, const LPARAM lparam)
    {
        constexpr LPARAM repeat_flag = 1 << 30;
        switch (message) {
            case WM_KEYDOWN:
                return (lparam & repeat_flag) ? std::nullopt : std::optional<long>(static_cast<long>(wparam));
            case WM_SYSKEYDOWN:
                return static_cast<long>(wparam);
            case WM_XBUTTONDOWN:
                return MouseButtonKey(wparam);
            case WM_MBUTTONDOWN:
                return MouseButtonKey(wparam);
            case WM_XBUTTONDBLCLK:
                return MouseButtonKey(wparam);
            case WM_MBUTTONDBLCLK:
                return VK_MBUTTON;
            default:
                return std::nullopt;
        }
    }

    inline bool IsTriggered(const Hotkey& hotkey, const UINT message, const WPARAM wparam, const LPARAM lparam)
    {
        const auto key = PressedKey(message, wparam, lparam);
        return hotkey.key && key && *key == hotkey.key && CurrentModifier() == hotkey.modifier;
    }

    inline bool DrawSelector(Hotkey& hotkey, const float width, const char* unset_label = "Set hotkey")
    {
        static Hotkey pending;
        auto changed = false;
        ImGui::PushItemWidth(width);
        if (ImGui::Button(hotkey.key ? Describe(hotkey).c_str() : unset_label)) {
            pending = {};
            ImGui::OpenPopup("Select Hotkey");
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Click to change hotkey");
        }
        if (ImGui::BeginPopup("Select Hotkey")) {
            ImGui::TextUnformatted("Press key");
            if (GetForegroundWindow() != GW::MemoryMgr::GetGWWindowHandle()) {
                pending = {};
            }
            else if (!pending.key) {
                for (auto vkey = 1; vkey < 256; ++vkey) {
                    switch (vkey) {
                        case VK_CONTROL:
                        case VK_LCONTROL:
                        case VK_RCONTROL:
                        case VK_SHIFT:
                        case VK_LSHIFT:
                        case VK_RSHIFT:
                        case VK_MENU:
                        case VK_LMENU:
                        case VK_RMENU:
                        case VK_LBUTTON:
                        case VK_RBUTTON:
                            continue;
                        default:
                            break;
                    }
                    if (!(GetAsyncKeyState(vkey) & 0x8000)) continue;
                    pending.key = vkey;
                    if (GetAsyncKeyState(VK_CONTROL) & 0x8000) pending.modifier |= ModKey_Control;
                    if (GetAsyncKeyState(VK_SHIFT) & 0x8000) pending.modifier |= ModKey_Shift;
                    if (GetAsyncKeyState(VK_MENU) & 0x8000) pending.modifier |= ModKey_Alt;
                    break;
                }
            }
            else if (!(GetAsyncKeyState(pending.key) & 0x8000)) {
                hotkey = pending;
                changed = true;
                pending = {};
                ImGui::CloseCurrentPopup();
            }

            ImGui::TextUnformatted(Describe(pending).c_str());
            ImGui::EndPopup();
        }
        ImGui::PopItemWidth();
        return changed;
    }
}

template <>
struct std::hash<Hotkeys::Hotkey> {
    std::size_t operator()(const Hotkeys::Hotkey& hotkey) const
    {
        const auto hasher = std::hash<long>{};
        auto hash = hasher(hotkey.key);
        hash ^= hasher(hotkey.modifier) + 0x9e3779b9 + (hash << 6) + (hash >> 2);
        return hash;
    }
};
