#include "Window.hpp"

namespace
{
	struct Callbacks
	{
		Utils::Delegate<void(uint16_t scancode, bool is_e0, bool is_down)> on_raw_key;
		Utils::Delegate<void(int32_t delta_x, int32_t delta_y)> on_raw_mouse_delta;
		Utils::Delegate<void(uint16_t button_flags, int16_t wheel_delta)> on_raw_mouse_button;
		Utils::Delegate<void(uint32_t width, uint32_t height)> on_resize;
	};

	Callbacks g_callbacks = {};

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
			DestroyWindow(hwnd);
			return 0;

		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;

		default:
			return DefWindowProcW(hwnd, msg, w_param, l_param);
		}
	}
}

namespace Window
{
	HRESULT Create(HINSTANCE h_instance, LPCWSTR class_name, LPCWSTR window_title, int width, int height, HWND& out_window_handle)
	{
		WNDCLASSEXW window_class = {};
		window_class.cbSize = sizeof(WNDCLASSEXW);
		window_class.style = CS_HREDRAW | CS_VREDRAW;
		window_class.lpfnWndProc = WndProc;
		window_class.hInstance = h_instance;
		window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
		window_class.lpszClassName = class_name;

		if (!RegisterClassExW(&window_class))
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

		out_window_handle = CreateWindowExW(window_ex_style, class_name, window_title, window_style, CW_USEDEFAULT, CW_USEDEFAULT, window_rect.right - window_rect.left, window_rect.bottom - window_rect.top, nullptr, nullptr, h_instance, nullptr);
		if (!out_window_handle)
		{
			return HRESULT_FROM_WIN32(GetLastError());
		}

		RAWINPUTDEVICE rids[2] = {};

		rids[0].usUsagePage = HID_USAGE_PAGE_GENERIC;
		rids[0].usUsage = HID_USAGE_GENERIC_MOUSE;
		rids[0].dwFlags = 0;
		rids[0].hwndTarget = out_window_handle;

		rids[1].usUsagePage = HID_USAGE_PAGE_GENERIC;
		rids[1].usUsage = HID_USAGE_GENERIC_KEYBOARD;
		rids[1].dwFlags = 0;
		rids[1].hwndTarget = out_window_handle;

		constexpr UINT kNumDevices = sizeof(rids) / sizeof(rids[0]);

		if (!RegisterRawInputDevices(rids, kNumDevices, sizeof(RAWINPUTDEVICE)))
		{
			return HRESULT_FROM_WIN32(GetLastError());
		}

		ShowWindow(out_window_handle, SW_SHOW);
		UpdateWindow(out_window_handle);
		return S_OK;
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
}