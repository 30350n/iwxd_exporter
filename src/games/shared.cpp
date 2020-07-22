#include "../stdafx.hpp"
#include "shared.hpp"
#define _SSIZE_T_DEFINED
#include <zip.h>
#include <minilzo.hpp>

namespace shared
{
	Vector2 unpackPackedTexCoords(const uint32_t packed)
	{
		Vector2 result;

		uint16_t* data = (uint16_t*)& packed;

		result[0] = util::half2float(data[1]);
		result[1] = 1.0f - util::half2float(data[0]);

		return result;
	}

	Vector3 unpackPackedUnitVec_A(const uint32_t packed)
	{
		Vector3 result;

		uint8_t* data = (uint8_t*)& packed;
		float scale = (float)(data[3] + 192.0f) / 32385.0f;

		result[0] = (float)(data[0] - 127.0f) * scale;
		result[1] = (float)(data[1] - 127.0f) * scale;
		result[2] = (float)(data[2] - 127.0f) * scale;

		return result;
	}

	Vector3 unpackPackedUnitVec_B(const uint32_t packed)
	{
		Vector3 result;

		uint32_t x = (((packed >> 0) & 0x3FF) - 2 * ((packed >> 0) & 0x200) + 0x40400000);
		uint32_t y = (((packed >> 10) & 0x3FF) - 2 * ((packed >> 10) & 0x200) + 0x40400000);
		uint32_t z = (((packed >> 20) & 0x3FF) - 2 * ((packed >> 20) & 0x200) + 0x40400000);

		result[0] = (reinterpret_cast<float&>(x) - 3.0f) * 8208.0312f;
		result[1] = (reinterpret_cast<float&>(y) - 3.0f) * 8208.0312f;
		result[2] = (reinterpret_cast<float&>(z) - 3.0f) * 8208.0312f;

		return result;
	}

	Vector3 unpackPackedUnitVec_C(const uint32_t packed)
	{
		Vector3 result;

		result[0] = (float)((packed >> 0) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
		result[1] = (float)((packed >> 10) & 0x3FF) / 1023.0f * 2.0f - 1.0f;
		result[2] = (float)((packed >> 20) & 0x3FF) / 1023.0f * 2.0f - 1.0f;

		return result;
	}

	std::vector<std::filesystem::path> iwd_handler::iwds;
	std::map<std::string, size_t> iwd_handler::assetMap;

	bool iwd_handler::init()
	{
		std::filesystem::path iwd_directory = "main";
		if (!std::filesystem::is_directory(iwd_directory))
		{
#ifdef _DEBUG
			printf("%s is not a directory\n", iwd_directory.string().c_str());
#endif
			return false;
		}

		loadIWDs(iwd_directory);

		std::filesystem::path mod_directory = "mods";
		if (std::filesystem::is_directory(mod_directory))
		{
			for (auto& entry : std::filesystem::directory_iterator(mod_directory))
			{
				if (entry.is_directory())
				{
					loadIWDs(entry);
				}
			}
		}

		return true;
	}

	void iwd_handler::loadIWDs(std::filesystem::path directory)
	{
		if (!std::filesystem::is_directory(directory))
		{
			return;
		}

		for (auto& entry : std::filesystem::directory_iterator(directory))
		{
			if (entry.is_regular_file() && entry.path().extension() == ".iwd")
			{
				std::filesystem::path iwd_path = entry.path();
				if (zip_t* iwd = zip_open(iwd_path.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL, 'r'))
				{
					iwds.push_back(iwd_path);

#ifdef _DEBUG
					printf("loading %s\n", iwd_path.string().c_str());
#endif

					uint32_t assetCount = zip_total_entries(iwd);
					for (uint32_t i = 0; i < assetCount; i++)
					{
						zip_entry_openbyindex(iwd, i);
						assetMap[zip_entry_name(iwd)] = iwds.size() - 1;
					}

					zip_close(iwd);
				}
			}
		}
	}

	std::filesystem::path iwd_handler::getTempAsset(const std::string & assetPath)
	{
		std::filesystem::path result = "";

		auto it = assetMap.find(assetPath);
		if (it != assetMap.end())
		{
			if (zip_t * iwd = zip_open(iwds[it->second].string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL, 'r'))
			{
				std::string filename = "iwxd_tmp" + std::filesystem::path(assetPath).extension().string();
				result = std::filesystem::temp_directory_path() / filename;
				std::filesystem::create_directories(result.parent_path());
				zip_entry_open(iwd, assetPath.c_str());
				zip_entry_fread(iwd, result.string().c_str());

				zip_close(iwd);
			}
		}

		return result;
	}

	std::filesystem::path iwd_handler::getTempImage(const std::string& name)
	{
		return getTempAsset("images/" + name + ".iwi");
	}

	std::vector<std::filesystem::path> ipak_handler::ipaks;
	std::map<uint32_t, ipak_handler::ipak_asset> ipak_handler::assetMap;
	std::map<std::string, uint32_t> ipak_handler::assetNameToHash;

	bool ipak_handler::init()
	{
		std::filesystem::path zone_directory = "zone";
		if (!std::filesystem::is_directory(zone_directory))
		{
#ifdef _DEBUG
			printf("%s is not a directory\n", zone_directory.string().c_str());
#endif
			return false;
		}

		for (auto& entry : std::filesystem::directory_iterator(zone_directory))
		{
			if (entry.is_directory())
			{
				loadIPAKs(entry);
			}
		}

		return true;
	}

	void ipak_handler::loadIPAKs(std::filesystem::path directory)
	{
		if (!std::filesystem::is_directory(directory))
		{
			return;
		}

		for (auto& entry : std::filesystem::directory_iterator(directory))
		{
			if (entry.is_regular_file() && entry.path().extension() == ".ipak")
			{
				std::filesystem::path ipak_path = entry.path();
				auto file = std::ifstream(ipak_path, std::ifstream::binary);

				auto header = IPAKHeader(file);
				if (header.identifier == 0x4950414B)
				{
					ipaks.push_back(ipak_path);

					IPAKSegment infoSegment, dataSegment;
					bool foundInfo, foundData = false;
					for (uint32_t i = 0; i < header.segmentCount; i++)
					{
						auto segment = IPAKSegment(file);

						switch(segment.type)
						{
							case IPAKSegmentType::INFO:
								infoSegment = segment;
								foundInfo = true;
								break;

							case IPAKSegmentType::DATA:
								dataSegment = segment;
								foundData = true;
								break;
						}
					}

					if (foundInfo && foundData)
					{
						file.seekg(infoSegment.offset);

						for (uint32_t i = 0; i < infoSegment.entryCount; i++)
						{
							auto entry = IPAKEntry(file);

							ipak_asset asset;
							asset.ipak = ipaks.size() - 1;
							asset.offset = dataSegment.offset + entry.offset;
							asset.size = entry.size;
							assetMap[(uint32_t)(entry.key >> 32)] = asset;
						}
					}
				}

				file.close();
			}
		}
	}

	std::filesystem::path ipak_handler::getTempAsset(const std::string& assetName)
	{
		std::filesystem::path filePath = "";

		auto hashIt = assetNameToHash.find(assetName);
		if (hashIt == assetNameToHash.end())
		{
			return filePath;
		}
		
		auto assetIt = assetMap.find(hashIt->second);
		if (assetIt == assetMap.end())
		{
			return filePath;
		}

		auto asset = assetIt->second;
		auto ipakFile = std::ifstream(ipaks[asset.ipak], std::ifstream::binary);
		ipakFile.seekg(asset.offset);
		
		std::string filename = "iwxd_tmp.ipak_asset";
		filePath = std::filesystem::temp_directory_path() / filename;
		std::filesystem::create_directories(filePath.parent_path());
		auto assetFile = std::ofstream(filePath, std::ofstream::binary);

		uint32_t bufferSize = 0x1000000;
		auto blockBuffer = new uint8_t[bufferSize];

		lzo_uint uncompressedSize = bufferSize;
		auto uncompressedBlockBuffer = new uint8_t[bufferSize];

		while ((uint32_t)ipakFile.tellg() - asset.offset < asset.size)
		{
			auto header = IPAKDataHeader(ipakFile);
			for (uint32_t i = 0; i < header.count; i++)
			{
				auto info = header.blockInfo[i];
				switch (info.isCompressed)
				{
					case 0:
						ipakFile.read((char*)blockBuffer, info.size);
						assetFile.write((char*)blockBuffer, info.size);
						break;

					case 1:
						ipakFile.read((char*)blockBuffer, info.size);
						uncompressedSize = bufferSize;
						lzo1x_decompress_safe(blockBuffer, info.size, uncompressedBlockBuffer, &uncompressedSize, nullptr);
						assetFile.write((char*)uncompressedBlockBuffer, uncompressedSize);
						break;

					default:
						ipakFile.ignore(info.size);
						break;
				}
			}

			uint32_t nextSegment = ((uint32_t)ipakFile.tellg() + 0x7F) & 0xFFFFFF80;
			ipakFile.seekg(nextSegment);
		}

		delete[] blockBuffer;
		delete[] uncompressedBlockBuffer;
		
		ipakFile.close();
		assetFile.close();

		return filePath;
	}

	std::filesystem::path ipak_handler::getTempImage(const std::string& name)
	{
		return getTempAsset(name);
	}

	void ipak_handler::addAssetName(std::string name, uint32_t hash)
	{
		assetNameToHash[name] = hash;
	}
}