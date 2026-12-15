#include "ShaderArchive.hpp"
#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <utility>

namespace
{
	uint32_t ReadUInt32(std::span<const std::byte> contents, size_t& offset)
	{
		if (offset > contents.size() || contents.size() - offset < sizeof(uint32_t))
		{
			throw std::runtime_error("Shader archive is truncated.");
		}

		uint32_t value = 0;
		for (unsigned int index = 0; index < sizeof(uint32_t); ++index)
		{
			value |= static_cast<uint32_t>(std::to_integer<uint8_t>(contents[offset++])) << (index * 8);
		}
		return value;
	}

	void ValidateRange(std::span<const std::byte> contents, size_t offset, size_t size)
	{
		if (offset > contents.size() || size > contents.size() - offset)
		{
			throw std::runtime_error("Shader archive is truncated.");
		}
	}

	void ParseShaderArchive(std::span<const std::byte> data, Graphics::Shaders::ShaderIndex& entries)
	{
		if (data.size() < 8 || std::to_integer<char>(data[0]) != 'S' || std::to_integer<char>(data[1]) != 'H' || std::to_integer<char>(data[2]) != 'D' || std::to_integer<char>(data[3]) != 'R')
		{
			throw std::runtime_error("Shader archive has an invalid header.");
		}

		size_t offset = 4;
		const uint32_t entry_count = ReadUInt32(data, offset);
		if (entry_count > (data.size() - offset) / 9)
		{
			throw std::runtime_error("Shader archive contains an invalid entry count.");
		}
		entries.reserve(entry_count);

		for (uint32_t entry_index = 0; entry_index < entry_count; ++entry_index)
		{
			const uint32_t name_size = ReadUInt32(data, offset);
			if (name_size == 0)
			{
				throw std::runtime_error("Shader archive contains an empty shader name.");
			}
			ValidateRange(data, offset, name_size);
			std::string name(reinterpret_cast<const char*>(data.data() + offset), name_size);
			offset += name_size;

			const uint32_t bytecode_size = ReadUInt32(data, offset);
			ValidateRange(data, offset, bytecode_size);
			if (!entries.emplace(std::move(name), Graphics::Shaders::ShaderEntry{ offset, bytecode_size }).second)
			{
				throw std::runtime_error("Shader archive contains a duplicate shader name.");
			}
			offset += bytecode_size;
		}

		if (offset != data.size())
		{
			throw std::runtime_error("Shader archive contains unexpected trailing data.");
		}
	}
}

namespace Graphics::Shaders
{
	void LoadShaderArchive(const std::filesystem::path& path, std::vector<std::byte>& contents, ShaderIndex& index)
	{
		std::ifstream input(path, std::ios::binary | std::ios::ate);
		if (!input)
		{
			throw std::runtime_error("Failed to open shader archive: " + path.string());
		}

		const std::streamoff file_size = input.tellg();
		if (file_size < 0 || static_cast<uintmax_t>(file_size) > std::numeric_limits<size_t>::max() || static_cast<uintmax_t>(file_size) > static_cast<uintmax_t>(std::numeric_limits<std::streamsize>::max()))
		{
			throw std::runtime_error("Shader archive is too large to load: " + path.string());
		}

		std::vector<std::byte> loaded_contents(static_cast<size_t>(file_size));
		input.seekg(0, std::ios::beg);
		if (!loaded_contents.empty())
		{
			input.read(reinterpret_cast<char*>(loaded_contents.data()), static_cast<std::streamsize>(loaded_contents.size()));
			if (!input)
			{
				throw std::runtime_error("Failed to read shader archive: " + path.string());
			}
		}

		ShaderIndex loaded_index;
		ParseShaderArchive(loaded_contents, loaded_index);
		contents = std::move(loaded_contents);
		index = std::move(loaded_index);
	}

	std::span<const std::byte> GetShader(std::span<const std::byte> contents, const ShaderIndex& index, std::string_view name)
	{
		const auto entry = index.find(name);
		if (entry == index.end())
		{
			throw std::out_of_range("Shader not found in archive: " + std::string(name));
		}

		return contents.subspan(entry->second.offset, entry->second.size);
	}

	std::string GetShaderText(std::span<const std::byte> contents, const ShaderIndex& index, std::string_view name)
	{
		const std::span<const std::byte> shader = GetShader(contents, index, name);
		if (shader.empty())
		{
			return {};
		}

		return std::string(reinterpret_cast<const char*>(shader.data()), shader.size());
	}

	bool ContainsShader(const ShaderIndex& index, std::string_view name)
	{
		return index.find(name) != index.end();
	}

	size_t GetShaderCount(const ShaderIndex& index) noexcept
	{
		return index.size();
	}

	size_t ShaderStringHash::operator()(std::string_view value) const noexcept
	{
		return std::hash<std::string_view>{}(value);
	}
}
