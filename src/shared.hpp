#pragma once

namespace shared
{
	extern Vector2 unpackPackedTexCoords(const uint32_t packed);

	extern Vector3 unpackPackedUnitVec_A(const uint32_t packed);
	extern Vector3 unpackPackedUnitVec_B(const uint32_t packed);
	extern Vector3 unpackPackedUnitVec_C(const uint32_t packed);

	template<typename COD>
	std::string getDemoName()
	{
		return util::sanitized(COD::demoName);
	}

	template<typename COD>
	std::string getMapName()
	{
		return COD::Dvar_FindVar("mapname")->current.string;
	}

	enum ExportOptions
	{
		EO_NONE,
		EO_NORMAL,
		EO_CUBEMAP,
	};

	struct ExportImage
	{
		std::string name;
		ExportOptions options;

		bool operator==(const ExportImage& rhs) const
		{
			return this->name == rhs.name;
		}
	};

	template<typename COD>
	void exportImages(std::unordered_set<ExportImage> images, std::filesystem::path textureDirectory, bool overwrite=false)
	{
		std::filesystem::create_directories(textureDirectory);
		if (!std::filesystem::exists(textureDirectory))
		{
			printf("Failed to create directory: %s!\n",textureDirectory.string().c_str());
			printf("Failed to export images!\n");
			return;
		}

		size_t exportedCount = 0;
		uintmax_t exportedSize = 0;

		for (auto& eimage : images)
		{
			std::filesystem::path path = textureDirectory / (eimage.name + ".tga");
			if (!std::filesystem::is_regular_file(path) || overwrite)
			{
				std::filesystem::path tempPath = COD::assetHandler.getTempAsset("images/" + eimage.name + ".iwi");
				if (tempPath == "")
				{
					printf("Failed to export %s.iwi\n", eimage.name.c_str());
					continue;
				}

				auto img = image::load_iwi(tempPath);
				if (!img || !img->GetPixels())
				{
					printf("Failed to load %s.iwi\n", eimage.name.c_str());
					continue;
				}

				if (img)
				{
					switch (eimage.options)
					{
						case ExportOptions::EO_NORMAL: 
							image::patchNormalmap(img);
							break;

						case ExportOptions::EO_CUBEMAP:
							image::patchCubemap(img);
							break;
					}

					DirectX::SaveToTGAFile(*img->GetImage(0, 0, 0), path.c_str());

					exportedSize += std::filesystem::file_size(path);
					exportedCount++;
					printf("\r                                                                               ");
					printf("\rExporting %s [%6.1f MiB]", eimage.name.c_str(), exportedSize / (float)util::MIB_IN_BYTES);
				}
			}
		}

		printf("\r                                                                               ");
		printf("\rExported %d textures [%6.1f MiB]\n", exportedCount, exportedSize / (float)util::MIB_IN_BYTES);
	}

	struct iwd_handler
	{
		static std::vector<std::filesystem::path> iwds;
		static std::map<std::string, size_t> assetMap;

		static bool init();
		static bool exists(const std::string& assetPath);
		static std::filesystem::path getTempAsset(const std::string& assetPath);
	};

	enum GameID:uint8_t
	{
		IW3,
		IW4,
		IW5,
		T6,
		H1,
	};

	enum TextureType:uint8_t
	{
		TT_UNKNOWN,
		TT_COLOR,
		TT_NORMAL,
		TT_SPECULAR,
		TT_WATER,
		TT_HEIGHT,
		TT_OCCLUSION,
	};
}

template<>
struct std::hash<shared::ExportImage>
{
	size_t operator()(const shared::ExportImage& obj) const
	{
		return hash<std::string>()(obj.name);
	}
};