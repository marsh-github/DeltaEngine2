#pragma once
#include <Windows.h>
#include <hidusage.h>
#include <cstdint>

#include "../Utils/Delegate.hpp"

namespace IO::Window
{
    HRESULT Create(HINSTANCE h_instance, LPCWSTR class_name, HICON h_icon, LPCWSTR window_title, int width, int height, bool maximized);
    bool ProcessMessages(int* exit_code = nullptr);
    void Destroy();
    HWND GetHandle();
    void SetRawKeyCallback(Utils::Delegate<void(uint16_t scancode, bool is_e0, bool is_down)> callback);
    void SetRawMouseDeltaCallback(Utils::Delegate<void(int32_t delta_x, int32_t delta_y)> callback);
    void SetRawMouseButtonCallback(Utils::Delegate<void(uint16_t button_flags, int16_t wheel_delta)> callback);
    void SetResizeCallback(Utils::Delegate<void(uint32_t width, uint32_t height)> callback);
    void SetCloseCallback(Utils::Delegate<void()> callback);
}