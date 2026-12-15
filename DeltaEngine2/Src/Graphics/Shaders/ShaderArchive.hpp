#pragma once
#include <cstddef>
#include <filesystem>
#include <functional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Graphics::Shaders
{
	struct ShaderEntry
	{
		size_t offset;
		size_t size;
	};

	struct ShaderStringHash
	{
		using is_transparent = void;
		size_t operator()(std::string_view value) const noexcept;
	};

	using ShaderIndex = std::unordered_map<std::string, ShaderEntry, ShaderStringHash, std::equal_to<>>;

	void LoadShaderArchive(const std::filesystem::path& path, std::vector<std::byte>& contents, ShaderIndex& index);
	std::span<const std::byte> GetShader(std::span<const std::byte> contents, const ShaderIndex& index, std::string_view name);
	std::string GetShaderText(std::span<const std::byte> contents, const ShaderIndex& index, std::string_view name);
	bool ContainsShader(const ShaderIndex& index, std::string_view name);
	size_t GetShaderCount(const ShaderIndex& index) noexcept;
}