#pragma once

// unpackPackedUnitVec_B, unpackPackedUnitVec_C, ipak_handler
// credit: https://github.com/dtzxporter/WraithXArchon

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
		static std::filesystem::path getTempAsset(const std::string& assetPath);
		static std::filesystem::path getTempImage(const std::string& name);
	};

	struct ipak_handler
	{
		struct ipak_asset
		{
			size_t ipak;
			uint32_t offset;
			uint32_t size;
		};

		static std::vector<std::filesystem::path> ipaks;
		static std::map<uint32_t, ipak_asset> assetMap;
		static std::map<std::string, uint32_t> assetNameToHash;

		static bool init();
		static void loadIPAKs(std::filesystem::path directory);
		static std::filesystem::path getTempAsset(const std::string& assetName);
		static std::filesystem::path getTempImage(const std::string& name);
		static void addAssetName(std::string name, uint32_t hash);
	};

	struct IPAKHeader
	{
		uint32_t identifier;
		uint32_t version;
		uint32_t size;
		uint32_t segmentCount;

		IPAKHeader(std::ifstream& file)
		{
			this->identifier = util::read<uint32_t>(file);
			this->version = util::read<uint32_t>(file);
			this->size = util::read<uint32_t>(file);
			this->segmentCount = util::read<uint32_t>(file);
		}
	};

	enum IPAKSegmentType
	{
		INFO = 0x1,
		DATA = 0x2,
	};

	struct IPAKSegment
	{
		IPAKSegmentType type;
		uint32_t offset;
		uint32_t size;
		uint32_t entryCount;
		IPAKSegment() = default;
		IPAKSegment(std::ifstream& file)
		{
			this->type = util::read<IPAKSegmentType>(file);
			this->offset = util::read<uint32_t>(file);
			this->size = util::read<uint32_t>(file);
			this->entryCount = util::read<uint32_t>(file);
		}
	};

	struct IPAKBlockInfo
	{
		uint32_t size;
		uint8_t isCompressed;
	};

	struct IPAKDataHeader
	{
		uint32_t offset;
		uint32_t count;
		std::array<IPAKBlockInfo, 31> blockInfo;

		IPAKDataHeader(std::ifstream& file)
		{
			auto packed = util::read<uint32_t>(file);
			this->offset = packed & 0xFFFFFF;
			this->count = packed >> 24;
			for (uint32_t i = 0; i < 31; i++)
			{
				IPAKBlockInfo info;
				auto packed = util::read<uint32_t>(file);
				info.size = packed & 0xFFFFFF;
				info.isCompressed = packed >> 24;
				this->blockInfo[i] = info;
			}
		}
	};

	struct IPAKEntry
	{
		uint64_t key;
		uint32_t offset;
		uint32_t size;

		IPAKEntry(std::ifstream& file)
		{
			this->key = util::read<uint64_t>(file);
			this->offset = util::read<uint32_t>(file);
			this->size = util::read<uint32_t>(file);
		}
	};
}