#pragma once

#include "image.hpp"
#include "shared.hpp"

#ifdef X86
#define MAX_LAYERS 8
#define MAX_TEXTURES 8
/*#else
#define MAX_LAYERS 1
#define MAX_TEXTURES 64*/
#endif

namespace codmap
{
	const uint8_t FORMATVERSION = 3;
	const std::filesystem::path MAIN_DIRECTORY = "maps";
	const std::filesystem::path TEXTURE_DIRECTORY = MAIN_DIRECTORY / "textures";

	struct Texture
	{
		std::string name;
		shared::TextureType type;

		bool isCubemap;

		void write(std::ofstream& file);
	};

	struct Material
	{
		std::string name;
		uint8_t sortKey;
		uint32_t flags;

		uint8_t textureCount;
		Texture textures[MAX_TEXTURES];

		void write(std::ofstream& file);
	};

	struct Vertex
	{
		Vector3 pos;
		Vector3 normal;
		Vector2 uvs[MAX_LAYERS];
		uint8_t colors[MAX_LAYERS][4];
	};

	struct Triangle
	{
		uint32_t indices[3];
	};

	struct AABB
	{
		Vector3 min;
		Vector3 max;
	};

	struct Surface
	{
		uint8_t materialCount;
		uint32_t materialIndices[MAX_LAYERS];
		
		std::vector<Vertex> vertices;
		std::vector<Triangle> triangles;

		AABB aabb;

		void write(std::ofstream& file);
	};

	struct XModelInstance
	{
		Vector3 pos;
		Vector3 rot;
		float scale;
	};

	struct XModel
	{
		std::string name;
		std::vector<Surface> surfaces;
		std::vector<XModelInstance> instances;

		void write(std::ofstream& file);
	};

	struct Sky
	{
		Texture skyTexture;
		Vector3 sunColor;
		float sunIntensity;
		Vector3 sunRotation;

		void write(std::ofstream& file);
	};

	struct World
	{
		std::string name;
		Sky sky;
		std::vector<Material> materials;
		std::vector<XModel> xmodels;
		std::vector<Surface> surfaces;

		void write(std::ofstream& file);
	};

	template<typename COD>
	World getWorld(std::string name)
	{
		World result;

		auto gfxWorld = (typename COD::GfxWorld*)COD::DB_FindXAssetHeader(COD::XAssetType::GFXWORLD, "maps/mp/" + name + ".d3dbsp");

		result.name = name;

		result.sky.skyTexture.name = gfxWorld->skyImage->name;
		result.sky.skyTexture.type = shared::TextureType::TT_COLOR;
		result.sky.skyTexture.isCubemap = true;

		result.sky.sunColor = gfxWorld->sunParams.sunColor;
		result.sky.sunIntensity = gfxWorld->sunParams.sunIntensity;
		result.sky.sunRotation = gfxWorld->sunParams.sunRotation;

		std::vector<typename COD::Material*> materials;
		std::vector<typename COD::XModel*> xmodels;

		for (auto i = decltype(gfxWorld->modelCount){0}; i < gfxWorld->modelCount; i++)
		{
			XModelInstance instance;
			instance.pos = gfxWorld->models[i].origin;
			instance.rot = math::Matrix3x3::toEuler(gfxWorld->models[i].rotation);
			instance.scale = gfxWorld->models[i].scale;

			typename COD::XModel* xmodel = gfxWorld->models[i].xmodel;
			auto it = std::find(xmodels.begin(), xmodels.end(), xmodel);
			if (it != xmodels.end())
			{
				result.xmodels[it - xmodels.begin()].instances.push_back(instance);
			}
			else
			{
				xmodels.push_back(xmodel);

				XModel newModel;

				newModel.name = xmodel->name;

				auto surfaceCount = xmodel->lodInfo[COD::HIGHEST_LOD].surfaceCount;
				result.surfaces.reserve(surfaceCount);
				for (auto j = decltype(surfaceCount){0}; j < surfaceCount; j++)
				{
					typename COD::XSurface* xsurface = &xmodel->surfaces[j];

					Surface surface;

					surface.materialCount = 1;
					auto it = std::find(materials.begin(), materials.end(), xmodel->materials[j]);
					if (it != materials.end())
					{
						surface.materialIndices[0] = it - materials.begin();
					}
					else
					{
						surface.materialIndices[0] = materials.size();
						materials.push_back(xmodel->materials[j]);
					}

					auto vertexCount = xsurface->vertCount;
					surface.vertices.reserve(vertexCount);
					for (auto k = decltype(vertexCount){0}; k < vertexCount; k++)
					{
						Vertex vertex;

						vertex.pos = xsurface->verts[k].pos;
						vertex.normal = COD::unpackPackedUnitVec(xsurface->verts[k].normal);
						vertex.uvs[0] = shared::unpackPackedTexCoords(xsurface->verts[k].uv);
						
						for (uint8_t l = 0; l < 4; l++)
						{
							vertex.colors[0][l] = xsurface->verts[k].color[l];
						}

						surface.vertices.push_back(vertex);
					}

					auto triCount = xsurface->triCount;
					surface.triangles.reserve(triCount);
					for (auto k = decltype(triCount){0}; k < triCount; k++)
					{
						Triangle triangle;

						triangle.indices[0] = xsurface->indices[k * 3 + 0];
						triangle.indices[1] = xsurface->indices[k * 3 + 1];
						triangle.indices[2] = xsurface->indices[k * 3 + 2];

						surface.triangles.push_back(triangle);
					}

					result.surfaces.push_back(surface);
				}

				newModel.instances.push_back(instance);

				result.xmodels.push_back(newModel);
			}
		}

		auto surfaceCount = gfxWorld->surfaceCount;
		result.surfaces.reserve(surfaceCount);
		for (auto i = decltype(surfaceCount){0}; i < surfaceCount; i++)
		{
			typename COD::GfxSurface* gfxSurface = &gfxWorld->surfaces[i];

			Surface surface;

			surface.materialCount = 1;
			auto it = std::find(materials.begin(), materials.end(), gfxSurface->material);
			if (it != materials.end())
			{
				surface.materialIndices[0] = it - materials.begin();
			}
			else
			{
				surface.materialIndices[0] = materials.size();
				materials.push_back(gfxSurface->material);
			}

			std::vector<uint32_t> vertexIndices;

			auto triCount = gfxSurface->triCount;
			surface.triangles.reserve(triCount);
			for (auto j = decltype(triCount){0}; j < triCount; j++)
			{
				Triangle triangle;

				for (uint8_t k = 0; k < 3; k++)
				{
					auto index = gfxWorld->indices[gfxSurface->baseIndex + j * 3 + k];
					auto it = std::find(vertexIndices.begin(), vertexIndices.end(), index);
					if (it != vertexIndices.end())
					{
						triangle.indices[k] = it - vertexIndices.begin();
					}
					else
					{
						triangle.indices[k] = (uint32_t)vertexIndices.size();
						vertexIndices.push_back(index);
					}
				}

				surface.triangles.push_back(triangle);
			}

			surface.vertices.reserve(vertexIndices.size());
			for (auto& index : vertexIndices)
			{
				typename COD::GfxWorldVertex* gfxWorldVertex = &gfxWorld->vertices[gfxSurface->firstVertex + index];

				Vertex vertex;

				vertex.pos = gfxWorldVertex->pos;
				vertex.normal = COD::unpackPackedUnitVec(gfxWorldVertex->normal);

				vertex.uvs[0][0] = gfxWorldVertex->uv[0];
				vertex.uvs[0][1] = 1.0f - gfxWorldVertex->uv[1];

				for (uint8_t j = 0; j < 4; j++)
				{
					vertex.colors[0][j] = gfxWorldVertex->color[j];
				}

				surface.vertices.push_back(vertex);
			}

			result.surfaces.push_back(surface);
		}

		for (auto mat : materials)
		{
			Material material;

			material.name = mat->name;
			material.sortKey = mat->sortKey;
			material.flags = mat->surfaceTypeBits;

			auto textureCount = mat->textureCount;
			material.textureCount = textureCount;
			for (auto i = decltype(textureCount){0}; i < textureCount; i++)
			{
				auto it = COD::semanticToTextureType.find(mat->textures[i].semantic);
				if (it == COD::semanticToTextureType.end())
				{
					material.textures[i].type = shared::TextureType::TT_UNKNOWN;
				}
				else
				{
					material.textures[i].type = it->second;
				}

				typename COD::GfxImage* gfxImage;
				if (material.textures[i].type == shared::TextureType::TT_WATER)
				{
					gfxImage = mat->textures[i].info.water->map->image;
				}
				else
				{
					gfxImage = mat->textures[i].info.image;
				}

				material.textures[i].name = gfxImage->name;
				material.textures[i].isCubemap = gfxImage->mapType == COD::MapType::MAPTYPE_CUBE;
			}

			result.materials.push_back(material);
		}

		return result;
	}

	template<typename COD>
	void exportMap(bool overwrite)
	{
		std::string mapName = shared::getMapName<COD>();
		if (mapName == "")
		{
			printf("Failed to export map: Load a map first!\n");
			return;
		}

		std::string outputFileName = mapName + "." + COD::EXTENSION_MAP;
		std::filesystem::path outputFilePath = COD::DIRECTORY / MAIN_DIRECTORY / outputFileName;

		std::filesystem::create_directories(outputFilePath.parent_path());
		if (!std::filesystem::exists(outputFilePath.parent_path()))
		{
			printf("Failed to create directory: %s!\n", outputFilePath.parent_path().string().c_str());
			printf("Failed to export map!\n");
			return;
		}

		if (std::filesystem::exists(outputFilePath) && !overwrite)
		{
			printf("Skipped exporting map: %s already exists.\n", outputFileName.c_str());
			return;
		}

		std::ofstream outputFile(outputFilePath, std::ios::binary);

		uint64_t timeStamp = std::time(nullptr);
		util::write(outputFile, timeStamp);
		util::write(outputFile, FORMATVERSION);
		util::write(outputFile, util::getHWID());
		util::write(outputFile, (uint8_t)COD::GAME_ID);

		World world = getWorld<COD>(mapName);
		world.write(outputFile);

		printf("Exported %s [%6.1f MiB]\n", outputFileName.c_str(), outputFile.tellp() / (float)util::MIB_IN_BYTES);

		std::unordered_set<shared::ExportImage> images;
		images.insert({ world.sky.skyTexture.name, shared::ExportOptions::EO_CUBEMAP });
		for (auto& material : world.materials)
		{
			for (uint8_t i = 0; i < material.textureCount; i++)
			{
				shared::ExportOptions options = shared::ExportOptions::EO_NONE;
				if (material.textures[i].type == shared::TextureType::TT_NORMAL)
				{
					options = shared::ExportOptions::EO_NORMAL;
				}
				if (material.textures[i].isCubemap)
				{
					options = shared::ExportOptions::EO_CUBEMAP;
				}

				images.insert({ material.textures[i].name, options });
			}
		}

		shared::exportImages<COD>(images, COD::DIRECTORY / TEXTURE_DIRECTORY);

		outputFile.close();
	}
};
