#pragma once

#include <games/shared.hpp>
#include "image.hpp"

#define MAX_LAYERS 8
#define MAX_TEXTURES 8

namespace codshared
{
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
}

template<>
struct std::hash<codshared::ExportImage>
{
	size_t operator()(const codshared::ExportImage& obj) const
	{
		return hash<std::string>()(obj.name);
	}
};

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

	class progress
	{
		private:
			size_t current = 0;
			size_t goal = 0;

		public:
			bool done = false;

			progress& operator++();
			progress operator++(int);

			void setCurrent(size_t current);
			void setGoal(size_t goal);
			void get(size_t& currentProgress, size_t& totalProgress);
			void reset();
	};

	class string_table
	{
		private:
			std::vector<std::string> data;

		public:
			size_t insert(std::string key)
			{
				auto it = std::find(data.begin(), data.end(), key);
				if (it == this->data.end())
				{
					this->data.push_back(key);
					return this->data.size() - 1;
				}
				else
				{
					return it - data.begin();
				}
			}

			std::string& operator[](size_t index) { return data[index]; }
			std::string operator[](size_t index) const { return data[index]; }

			auto begin() { return this->data.begin(); }
			auto begin() const { return this->data.begin(); }
			auto end() { return this->data.end(); }
			auto end() const { return this->data.end(); }
			auto size() const { return this->data.size(); }
			void clear() { this->data.clear(); }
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
#ifdef _DEBUG
			printf("Warning: material->textureCount > MAX_TEXTURES (%d > %d)\n", material->textureCount, MAX_TEXTURES);
#endif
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
				result.textures[i].name = "water";
			}
			else
			{
				gfxImage = material->textures[i].info.image;
				result.textures[i].name = gfxImage->name;
				result.textures[i].isCubemap = gfxImage->mapType == COD::MapType::MAPTYPE_CUBE;
			}
		}

		return result;
	}

	template<typename COD>
	XModel getXModel(typename COD::XModel* xmodel, codshared::string_table& materialNameTable)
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

			auto vertexCount = xmodel->surfaces[i].vertexCount;
			surface.vertices.reserve(vertexCount);
			for (auto j = decltype(vertexCount){0}; j < vertexCount; j++)
			{
				Vertex vertex;

				vertex.pos = xmodel->surfaces[i].vertices[j].pos;
				vertex.normal = COD::unpackPackedUnitVec(xmodel->surfaces[i].vertices[j].normal);
				vertex.uvs[0] = shared::unpackPackedTexCoords(xmodel->surfaces[i].vertices[j].uv);

				vertex.vcs[0].r = xmodel->surfaces[i].vertices[j].color[0];
				vertex.vcs[0].g = xmodel->surfaces[i].vertices[j].color[1];
				vertex.vcs[0].b = xmodel->surfaces[i].vertices[j].color[2];
				vertex.vcs[0].a = xmodel->surfaces[i].vertices[j].color[3];

				surface.vertices.push_back(vertex);
			}

			size_t vertexIndex = 0;
			auto vertListCount = xmodel->surfaces[i].vertListCount;
			for (auto j = decltype(vertListCount){0}; j < vertListCount; j++)
			{
				auto vertexCount = xmodel->surfaces[i].vertList[j].vertexCount;
				for (auto k = decltype(vertexCount){0}; k < vertexCount; k++)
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

					surface.vertices[vertexIndex].boneWeights[0].boneIndex = xmodel->surfaces[i].vertexWeights[weigthDataIndex] / 64;
					surface.vertices[vertexIndex].boneWeights[0].weight = 1.0f;

					weigthDataIndex++;

					for (auto k = decltype(blendBonesMax){1}; k < boneCount; k++)
					{
						surface.vertices[vertexIndex].boneWeights[k].boneIndex = xmodel->surfaces[i].vertexWeights[weigthDataIndex] / 64;
						float weight = (float)xmodel->surfaces[i].vertexWeights[weigthDataIndex + 1] / (float)UINT16_MAX;

						weigthDataIndex += 2;

						surface.vertices[vertexIndex].boneWeights[k].weight = weight;
						surface.vertices[vertexIndex].boneWeights[0].weight -= weight;
					}

					vertexIndex++;
				}
			}

			auto triangleCount = xmodel->surfaces[i].triangleCount;
			surface.triangles.reserve(triangleCount);
			for (auto j = decltype(triangleCount){0}; j < triangleCount; j++)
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
#ifdef _DEBUG
			printf("Failed to load %s\n", name.c_str());
#endif
			return Material();
		}

		return getMaterial<COD>(material);
	}

	template<typename COD>
	XModel getXModelByName(std::string name, codshared::string_table& materialNameTable)
	{
		auto xmodel = (typename COD::XModel*)COD::DB_FindXAssetHeader(COD::XAssetType::XMODEL, name);

		if (!xmodel)
		{
#ifdef _DEBUG
			printf("Failed to load %s\n", name.c_str());
#endif
			return XModel();
		}

		return getXModel<COD>(xmodel, materialNameTable);
	}

	template<typename COD>
	std::string getMapName()
	{
		return COD::Dvar_FindVar("mapname")->current.string;
	}

	template<typename COD>
	void exportImages(std::unordered_set<ExportImage> images, std::filesystem::path textureDirectory, progress& progress, bool overwrite=false)
	{
		COD::loadImageAssets();

		std::filesystem::create_directories(textureDirectory);
		if (!std::filesystem::exists(textureDirectory))
		{
#ifdef _DEBUG
			printf("Failed to create directory: %s!\n", textureDirectory.string().c_str());
			printf("Failed to export images!\n");
#endif
			return;
		}

		progress.setGoal(images.size());

		for (auto& eimage : images)
		{
			std::filesystem::path path = textureDirectory / (eimage.name + ".tga");
			if (!std::filesystem::is_regular_file(path) || overwrite)
			{
				std::filesystem::path tempPath = COD::assetHandler.getTempImage(eimage.name);
				if (tempPath == "")
				{
#ifdef _DEBUG
					printf("Failed to export %s.iwi\n", eimage.name.c_str());
#endif
					continue;
				}

				auto img = image::load_iwi(tempPath);
				if (!img || !img->GetPixels())
				{
#ifdef _DEBUG
					printf("Failed to load %s.iwi\n", eimage.name.c_str());
#endif
					continue;
				}

				if (img)
				{
					switch (eimage.options)
					{
						case ExportOptions::EO_NORMAL:
							switch (COD::GAME_ID)
							{
								case codshared::GameID::IW3:
								case codshared::GameID::IW4:
								case codshared::GameID::IW5:
									image::patchNormalmap_A(img);
									break;

								case codshared::GameID::T6:
									image::patchNormalmap_B(img);
									break;
							}
							break;

						case ExportOptions::EO_CUBEMAP:
							image::patchCubemap(img);
							break;
					}

					DirectX::SaveToTGAFile(*img->GetImage(0, 0, 0), path.c_str());
				}
			}

			progress++;
		}

		progress.done = true;
	}
}
