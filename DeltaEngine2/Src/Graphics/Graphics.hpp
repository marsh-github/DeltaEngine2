#pragma once
#include <Windows.h>
#include <array>
#include <optional>

#include "../Utils/Delegate.hpp"

namespace Graphics
{
	enum class API
	{
		DirectX11,
		OpenGL,
		Vulkan
	};

	enum class QualityMode
	{
		Manual,
		Automatic
	};

	inline constexpr unsigned int kMinimumGraphicsLevel = 1;
	inline constexpr unsigned int kMaximumGraphicsLevel = 10;

	struct QualitySettings
	{
		QualityMode mode = QualityMode::Manual;
		unsigned int level = kMaximumGraphicsLevel;
		unsigned int target_fps = 60;
		Utils::Delegate<void(unsigned int)> on_level_changed = {};
	};

	struct LoopSettings
	{
		unsigned int fps_cap = 0;
		std::array<float, 4> clear_color = { 0.0f, 0.0f, 0.0f, 1.0f };
		Utils::Delegate<void(double)> on_update = {};
		Utils::Delegate<void(double)> on_render = {};
		QualitySettings quality = {};
		Utils::Delegate<void(double)> on_render_2d = {};
	};

	void Initialize(std::optional<API> api = std::nullopt);
	int Run(const LoopSettings& settings = {});
	HRESULT Clear(const std::array<float, 4>& color);
	HRESULT Present();
	HRESULT SetFullscreen(bool fullscreen);
	void SetFpsCap(unsigned int fps_cap);
	void WaitForFpsCap();
	bool SetQualityMode(QualityMode mode);
	bool SetGraphicsLevel(unsigned int level);
	bool SetQualityTargetFps(unsigned int target_fps);
	QualityMode GetQualityMode();
	unsigned int GetGraphicsLevel();
	void Cleanup();
}
