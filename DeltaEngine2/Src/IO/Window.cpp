#include "Window.hpp"
#include <iostream>

namespace
{
	struct Callbacks
	{
		Utils::Delegate<void(uint16_t scancode, bool is_e0, bool is_down)> on_raw_key;
		Utils::Delegate<void(int32_t delta_x, int32_t delta_y)> on_raw_mouse_delta;
		Utils::Delegate<void(uint16_t button_flags, int16_t wheel_delta)> on_raw_mouse_button;
		Utils::Delegate<void(uint32_t width, uint32_t height)> on_resize;
		Utils::Delegate<void()> on_close;
	};

	Callbacks g_callbacks = {};
	RAWINPUTDEVICE g_rids[2] = {};
	HWND g_hwnd = nullptr;
	WNDCLASSEXW g_window_class = {};

	LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM w_param, LPARAM l_param)
	{
		switch (msg)
		{
		case WM_INPUT:
		{
			UINT size = sizeof(RAWINPUT);
			alignas(8) uint8_t buffer[sizeof(RAWINPUT)];

			if (GetRawInputData(reinterpret_cast<HRAWINPUT>(l_param), RID_INPUT, buffer, &size, sizeof(RAWINPUTHEADER)) == static_cast<UINT>(-1))
			{
				return 0;
			}

			const auto* raw = reinterpret_cast<const RAWINPUT*>(buffer);

			if (raw->header.dwType == RIM_TYPEMOUSE)
			{
				if ((raw->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0)
				{
					g_callbacks.on_raw_mouse_delta.Invoke(raw->data.mouse.lLastX, raw->data.mouse.lLastY);
				}

				if (raw->data.mouse.usButtonFlags != 0)
				{
					g_callbacks.on_raw_mouse_button.Invoke(raw->data.mouse.usButtonFlags, static_cast<int16_t>(raw->data.mouse.usButtonData));
				}
			}
			else if (raw->header.dwType == RIM_TYPEKEYBOARD)
			{
				uint16_t scancode = raw->data.keyboard.MakeCode;
				bool is_down = (raw->data.keyboard.Flags & RI_KEY_BREAK) == 0;
				bool is_e0 = (raw->data.keyboard.Flags & RI_KEY_E0) != 0;

				g_callbacks.on_raw_key.Invoke(scancode, is_e0, is_down);
			}
			return 0;
		}

		case WM_SIZE:
			g_callbacks.on_resize.Invoke(LOWORD(l_param), HIWORD(l_param));
			return 0;

		case WM_CLOSE:
			g_callbacks.on_close.Invoke();
			IO::Window::Destroy();
			return 0;

		case WM_DESTROY:
			if (g_rids[0].usUsagePage != 0)
			{
				constexpr UINT kNumDevices = sizeof(g_rids) / sizeof(g_rids[0]);

				for (UINT i = 0; i < kNumDevices; ++i)
				{
					g_rids[i].dwFlags = RIDEV_REMOVE;
					g_rids[i].hwndTarget = nullptr;
				}

				RegisterRawInputDevices(g_rids, kNumDevices, sizeof(RAWINPUTDEVICE));
				ZeroMemory(g_rids, sizeof(g_rids));
			}
			PostQuitMessage(0);
			return 0;

		default:
			return DefWindowProcW(hwnd, msg, w_param, l_param);
		}
	}
}

namespace IO::Window
{
	HRESULT Create(HINSTANCE h_instance, LPCWSTR class_name, HICON h_icon, LPCWSTR window_title, int width, int height, bool maximized)
	{
		if (g_hwnd && IsWindow(g_hwnd))
		{
			return S_OK;
		}

		g_window_class.cbSize = sizeof(WNDCLASSEXW);
		g_window_class.style = CS_HREDRAW | CS_VREDRAW;
		g_window_class.lpfnWndProc = WndProc;
		g_window_class.hInstance = h_instance;
		g_window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		g_window_class.lpszClassName = class_name;
		g_window_class.hIcon = h_icon;
		g_window_class.hIconSm = h_icon;

		if (!RegisterClassExW(&g_window_class))
		{
			return HRESULT_FROM_WIN32(GetLastError());
		}

		DWORD window_style = WS_OVERLAPPEDWINDOW;
		DWORD window_ex_style = 0;
		RECT window_rect = {
			0,
			0,
			width,
			height
		};

		if (!AdjustWindowRectEx(&window_rect, window_style, FALSE, window_ex_style))
		{
			return HRESULT_FROM_WIN32(GetLastError());
		}

		g_hwnd = CreateWindowExW(window_ex_style, class_name, window_title, window_style, CW_USEDEFAULT, CW_USEDEFAULT, window_rect.right - window_rect.left, window_rect.bottom - window_rect.top, nullptr, nullptr, h_instance, nullptr);
		if (!g_hwnd)
		{
			return HRESULT_FROM_WIN32(GetLastError());
		}

		constexpr DWORD kRidFlags = 0;

		g_rids[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
		g_rids[0].usUsage = HID_USAGE_GENERIC_MOUSE;
		g_rids[0].dwFlags = kRidFlags;
		g_rids[0].hwndTarget = g_hwnd;

		g_rids[1].usUsagePage = HID_USAGE_PAGE_GENERIC;
		g_rids[1].usUsage = HID_USAGE_GENERIC_KEYBOARD;
		g_rids[1].dwFlags = kRidFlags;
		g_rids[1].hwndTarget = g_hwnd;

		constexpr UINT kNumDevices = sizeof(g_rids) / sizeof(g_rids[0]);

		if (!RegisterRawInputDevices(g_rids, kNumDevices, sizeof(RAWINPUTDEVICE)))
		{
			return HRESULT_FROM_WIN32(GetLastError());
		}

		ShowWindow(g_hwnd, maximized ? SW_SHOWMAXIMIZED : SW_SHOW);
		UpdateWindow(g_hwnd);
		return S_OK;
	}

	bool ProcessMessages(int* exit_code)
	{
		MSG message = {};
		while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
		{
			if (message.message == WM_QUIT)
			{
				if (exit_code)
				{
					*exit_code = static_cast<int>(message.wParam);
				}
				return false;
			}

			TranslateMessage(&message);
			DispatchMessageW(&message);
		}

		return true;
	}

	void Destroy()
	{
		if (g_hwnd && IsWindow(g_hwnd))
		{
			DestroyWindow(g_hwnd);
			g_hwnd = nullptr;
		}

		if (g_window_class.lpszClassName)
		{
			UnregisterClassW(g_window_class.lpszClassName, g_window_class.hInstance);
			ZeroMemory(&g_window_class, sizeof(g_window_class));
		}
	}

	HWND GetHandle()
	{
		return g_hwnd;
	}

	void SetRawKeyCallback(Utils::Delegate<void(uint16_t scancode, bool is_e0, bool is_down)> callback)
	{
		g_callbacks.on_raw_key = callback;
	}

	void SetRawMouseDeltaCallback(Utils::Delegate<void(int32_t delta_x, int32_t delta_y)> callback)
	{
		g_callbacks.on_raw_mouse_delta = callback;
	}

	void SetRawMouseButtonCallback(Utils::Delegate<void(uint16_t button_flags, int16_t wheel_delta)> callback)
	{
		g_callbacks.on_raw_mouse_button = callback;
	}

	void SetResizeCallback(Utils::Delegate<void(uint32_t width, uint32_t height)> callback)
	{
		g_callbacks.on_resize = callback;
	}

	void SetCloseCallback(Utils::Delegate<void()> callback)
	{
		g_callbacks.on_close = callback;
	}
}