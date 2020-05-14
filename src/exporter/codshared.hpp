#pragma once

#include <games/shared.hpp>
#include "image.hpp"

#define MAX_LAYERS 8
#define MAX_TEXTURES 8

namespace codshared
{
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

	struct Texture
	{
		std::string name;
		TextureType type;

		bool isCubemap;
	};

	struct Material
	{
		std::string name;
		uint8_t sortKey;
		uint32_t flags;

		uint8_t textureCount;
		std::array<Texture, MAX_TEXTURES> textures;

		void write(std::ofstream& file, std::function<void(std::ofstream& file, std::string value)> writeString);
	};

	struct Bone
	{
		std::string name;
		int16_t parent;
		Vector3 pos;
		Vector3 rot;
	};

	struct Color
	{
		uint8_t r;
		uint8_t g;
		uint8_t b;
		uint8_t a;

		bool operator==(const Color& rhs) const;
		void write(std::ofstream& file);
	};

	struct BoneWeight
	{
		uint16_t boneIndex;
		float weight;
	};

	struct Vertex
	{
		Vector3 pos;
		Vector3 normal;
		std::array<Vector2, MAX_LAYERS> uvs;
		std::array<Color, MAX_LAYERS> vcs;
		std::vector<BoneWeight> boneWeights;

		bool operator==(const Vertex& rhs) const;
	};

	struct Triangle
	{
		uint16_t indices[3];
	};

	struct AABB
	{
		Vector3 min;
		Vector3 max;
	};

	struct Surface
	{
		uint8_t materialCount;
		std::array<uint32_t, MAX_LAYERS> materialIndices;

		std::vector<Vertex> vertices;
		std::vector<Triangle> triangles;

		AABB aabb;

		void write(std::ofstream& file, bool writeWeights=true);
	};

	struct XModel
	{
		std::string name;

		std::vector<Bone> bones;
		std::vector<Surface> surfaces;

		void write(std::ofstream& file, bool writeBones, std::function<void(std::ofstream& file, std::string value)> writeString);
	};

	template<typename COD>
	Material getMaterial(typename COD::Material* material)
	{
		Material result;

		result.name = material->name;
		result.sortKey = material->sortKey;
		result.flags = material->surfaceTypeBits;

		result.textureCount = std::min(material->textureCount, (uint8_t)MAX_TEXTURES);
		if (material->textureCount > MAX_TEXTURES)
		{
			printf("Warning: material->textureCount > MAX_TEXTURES (%d > %d)\n", material->textureCount, MAX_TEXTURES);
		}

		for (uint8_t i = 0; i < result.textureCount; i++)
		{
			auto it = COD::semanticToTextureType.find(material->textures[i].semantic);
			if (it == COD::semanticToTextureType.end())
			{
				result.textures[i].type = codshared::TextureType::TT_UNKNOWN;
			}
			else
			{
				result.textures[i].type = it->second;
			}

			typename COD::GfxImage* gfxImage;
			if (result.textures[i].type == codshared::TextureType::TT_WATER)
			{
				gfxImage = material->textures[i].info.water->map->image;
				result.textures[i].name = "water";
			}
			else
			{
				gfxImage = material->textures[i].info.image;
				result.textures[i].name = gfxImage->name;
			}

			result.textures[i].isCubemap = gfxImage->mapType == COD::MapType::MAPTYPE_CUBE;
		}

		return result;
	}

	template<typename COD>
	XModel getXModel(typename COD::XModel* xmodel, util::table& materialNameTable)
	{
		XModel result;

		result.name = xmodel->name;

		result.bones.reserve(xmodel->boneCount);
		for (auto i = decltype(xmodel->boneCount){0}; i < xmodel->boneCount; i++)
		{
			Bone bone;

			bone.name = COD::SL_ConvertToString(xmodel->boneNames[i]);
			if (bone.name.empty())
			{
				bone.name = (i == 0) ? "tag_origin" : "tag_" + std::to_string(i);
			}

			bone.parent = i < xmodel->rootBoneCount ? i - 1 : i - xmodel->parentList[i - xmodel->rootBoneCount];

			bone.pos = xmodel->baseMats[i].pos;
			bone.rot = util::quaternionToEulerXModelBone(xmodel->baseMats[i].rot);

			result.bones.push_back(bone);
		}

		auto surfaceCount = xmodel->lodInfo[COD::HIGHEST_LOD].surfaceCount;
		result.surfaces.reserve(surfaceCount);
		for (auto i = decltype(surfaceCount){0}; i < surfaceCount; i++)
		{
			Surface surface;

			surface.materialCount = 1;
			surface.materialIndices[0] = materialNameTable.insert(xmodel->materials[i]->name);

			auto vertexCount = xmodel->surfaces[i].vertCount;
			surface.vertices.reserve(vertexCount);
			for (auto j = decltype(vertexCount){0}; j < vertexCount; j++)
			{
				Vertex vertex;

				vertex.pos = xmodel->surfaces[i].verts[j].pos;
				vertex.normal = COD::unpackPackedUnitVec(xmodel->surfaces[i].verts[j].normal);
				vertex.uvs[0] = shared::unpackPackedTexCoords(xmodel->surfaces[i].verts[j].uv);

				vertex.vcs[0].r = xmodel->surfaces[i].verts[j].color[0];
				vertex.vcs[0].g = xmodel->surfaces[i].verts[j].color[1];
				vertex.vcs[0].b = xmodel->surfaces[i].verts[j].color[2];
				vertex.vcs[0].a = xmodel->surfaces[i].verts[j].color[3];

				surface.vertices.push_back(vertex);
			}

			size_t vertexIndex = 0;
			auto vertListCount = xmodel->surfaces[i].vertListCount;
			for (auto j = decltype(vertListCount){0}; j < vertListCount; j++)
			{
				auto vertCount = xmodel->surfaces[i].vertList[j].vertCount;
				for (auto k = decltype(vertCount){0}; k < vertCount; k++)
				{
					BoneWeight weight;

					weight.boneIndex = xmodel->surfaces[i].vertList[j].boneOffset / 64;
					weight.weight = 1.0f;

					surface.vertices[vertexIndex].boneWeights.push_back(weight);

					vertexIndex++;
				}
			}

			uint16_t weigthDataIndex = 0;
			auto blendBonesMax = sizeof(xmodel->surfaces[i].weightCounts) / sizeof(xmodel->surfaces[i].weightCounts[0]);
			for (auto boneCount = decltype(blendBonesMax){1}; boneCount <= blendBonesMax; boneCount++)
			{
				auto weightCount = xmodel->surfaces[i].weightCounts[boneCount - 1];
				for (auto j = decltype(weightCount){0}; j < weightCount; j++)
				{
					surface.vertices[vertexIndex].boneWeights.resize(boneCount);

					surface.vertices[vertexIndex].boneWeights[0].boneIndex = xmodel->surfaces[i].vertsBlend[weigthDataIndex] / 64;
					surface.vertices[vertexIndex].boneWeights[0].weight = 1.0f;

					weigthDataIndex++;

					for (auto k = decltype(blendBonesMax){1}; k < boneCount; k++)
					{
						surface.vertices[vertexIndex].boneWeights[k].boneIndex = xmodel->surfaces[i].vertsBlend[weigthDataIndex] / 64;
						float weight = (float)xmodel->surfaces[i].vertsBlend[weigthDataIndex + 1] / (float)UINT16_MAX;

						weigthDataIndex += 2;

						surface.vertices[vertexIndex].boneWeights[k].weight = weight;
						surface.vertices[vertexIndex].boneWeights[0].weight -= weight;
					}

					vertexIndex++;
				}
			}

			auto triCount = xmodel->surfaces[i].triCount;
			surface.triangles.reserve(triCount);
			for (auto j = decltype(triCount){0}; j < triCount; j++)
			{
				Triangle triangle;

				triangle.indices[0] = xmodel->surfaces[i].indices[j * 3 + 0];
				triangle.indices[1] = xmodel->surfaces[i].indices[j * 3 + 1];
				triangle.indices[2] = xmodel->surfaces[i].indices[j * 3 + 2];

				if (triangle.indices[0] != triangle.indices[1]
					&& triangle.indices[0] != triangle.indices[2]
					&& triangle.indices[1] != triangle.indices[2])
				{
					surface.triangles.push_back(triangle);
				}
			}

			result.surfaces.push_back(surface);
		}

		return result;
	}

	template<typename COD>
	Material getMaterialByName(std::string name)
	{
		auto material = (typename COD::Material*)COD::DB_FindXAssetHeader(COD::XAssetType::MATERIAL, name);
		
		if (!material)
		{
			printf("Failed to load %s\n", name.c_str());
			return Material();
		}

		return getMaterial<COD>(material);
	}

	template<typename COD>
	XModel getXModelByName(std::string name, util::table& materialNameTable)
	{
		auto xmodel = (typename COD::XModel*)COD::DB_FindXAssetHeader(COD::XAssetType::XMODEL, name);

		if (!xmodel)
		{
			printf("Failed to load %s\n", name.c_str());
			return XModel();
		}

		return getXModel<COD>(xmodel, materialNameTable);
	}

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
	void exportImages(std::unordered_set<ExportImage> images, std::filesystem::path textureDirectory, bool overwrite = false)
	{
		std::filesystem::create_directories(textureDirectory);
		if (!std::filesystem::exists(textureDirectory))
		{
			printf("Failed to create directory: %s!\n", textureDirectory.string().c_str());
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
}

template<>
struct std::hash<codshared::ExportImage>
{
	size_t operator()(const codshared::ExportImage& obj) const
	{
		return hash<std::string>()(obj.name);
	}
};