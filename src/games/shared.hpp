#pragma once

namespace shared
{
	extern Vector2 unpackPackedTexCoords(const uint32_t packed);

	extern Vector3 unpackPackedUnitVec_A(const uint32_t packed);
	extern Vector3 unpackPackedUnitVec_B(const uint32_t packed);
	extern Vector3 unpackPackedUnitVec_C(const uint32_t packed);

	struct iwd_handler
	{
		static std::vector<std::filesystem::path> iwds;
		static std::map<std::string, size_t> assetMap;

		static bool init();
		static void loadIWDs(std::filesystem::path directory);
		static bool exists(const std::string& assetPath);
		static std::filesystem::path getTempAsset(const std::string& assetPath);
	};
}