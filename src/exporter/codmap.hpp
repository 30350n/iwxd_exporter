#pragma once

#include "image.hpp"
#include "codshared.hpp"
#include "merge.hpp"

namespace codmap
{
	const uint8_t FORMATVERSION = 3;
	const std::filesystem::path MAIN_DIRECTORY = "maps";
	const std::filesystem::path TEXTURE_DIRECTORY = MAIN_DIRECTORY / "textures";

	struct XModelInstance
	{
		Vector3 pos;
		Vector3 rot;
		float scale;
	};

	struct Model
	{
		codshared::XModel xmodel;
		std::vector<XModelInstance> instances;

		void write(std::ofstream& file);
	};

	struct Sky
	{
		codshared::Texture skyTexture;
		Vector3 sunColor;
		float sunIntensity;
		Vector3 sunRotation;

		void write(std::ofstream& file);
	};

	struct World
	{
		std::string name;
		Sky sky;
		std::vector<codshared::Material> materials;
		std::vector<Model> models;
		std::vector<codshared::Surface> surfaces;

		void write(std::ofstream& file, codshared::progress& progress);
	};

	struct map_progress
	{
		codshared::progress read;
		codshared::progress mergeSurfaces;
		codshared::progress combineSurfaces;
		codshared::progress mergeXModels;
		codshared::progress write;
		codshared::progress exportImages;

		void reset()
		{
			this->read.reset();
			this->mergeSurfaces.reset();
			this->combineSurfaces.reset();
			this->mergeXModels.reset();
			this->write.reset();
			this->exportImages.reset();
		}
	};

	template<typename COD>
	bool isMapLoaded()
	{
		std::string mapName = codshared::getMapName<COD>();
		return mapName != "";
	}

	template<typename COD>
	World getWorld(std::string name, codshared::progress& progress)
	{
		World result;

		auto gfxWorld = (typename COD::GfxWorld*)COD::DB_FindXAssetHeader(COD::XAssetType::GFXWORLD, "maps/mp/" + name + ".d3dbsp");

		result.name = name;

		result.sky.skyTexture.name = gfxWorld->skyImage->name;
		result.sky.skyTexture.type = codshared::TextureType::TT_COLOR;
		result.sky.skyTexture.isCubemap = true;

		//result.sky.sunColor = gfxWorld->sunParams.sunColor;
		//result.sky.sunIntensity = gfxWorld->sunParams.sunIntensity;
		//result.sky.sunRotation = gfxWorld->sunParams.sunRotation;

		codshared::string_table materialNameTable;
		std::vector<typename COD::XModel*> xmodels;

		progress.setGoal(gfxWorld->modelCount + gfxWorld->surfaceCount);
		for (auto i = decltype(gfxWorld->modelCount){0}; i < gfxWorld->modelCount; i++)
		{
			XModelInstance instance;
			instance.pos = gfxWorld->models[i].origin;
			instance.rot = math::Matrix3x3::toEuler(math::Matrix3x3(gfxWorld->models[i].rotation).transposed());
			instance.scale = gfxWorld->models[i].scale;

			auto xmodel = gfxWorld->models[i].xmodel;
			auto it = std::find(xmodels.begin(), xmodels.end(), xmodel);
			if (it != xmodels.end())
			{
				result.models[it - xmodels.begin()].instances.push_back(instance);
			}
			else
			{
				Model newModel;
				newModel.xmodel = codshared::getXModel<COD>(xmodel, materialNameTable);
				newModel.instances.push_back(instance);

				xmodels.push_back(xmodel);
				result.models.push_back(newModel);
			}

			progress++;
		}

		auto surfaceCount = gfxWorld->surfaceCount;
		result.surfaces.reserve(surfaceCount);
		for (auto i = decltype(surfaceCount){0}; i < surfaceCount; i++)
		{
			auto gfxSurface = &gfxWorld->surfaces[i];

			codshared::Surface surface;

			surface.materialCount = 1;
			surface.materialIndices[0] = materialNameTable.insert(gfxSurface->material->name);

			std::vector<uint32_t> vertexIndices;

			auto triangleCount = gfxSurface->triangleCount;
			surface.triangles.reserve(triangleCount);
			for (auto j = decltype(triangleCount){0}; j < triangleCount; j++)
			{
				codshared::Triangle triangle;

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
						triangle.indices[k] = (uint16_t)vertexIndices.size();
						vertexIndices.push_back(index);
					}
				}

				surface.triangles.push_back(triangle);
			}

			surface.vertices.reserve(vertexIndices.size());
			for (auto& index : vertexIndices)
			{
				typename COD::GfxWorldVertex* gfxWorldVertex = &gfxWorld->vertices[gfxSurface->firstVertex + index];

				codshared::Vertex vertex;

				vertex.pos = gfxWorldVertex->pos;
				vertex.normal = COD::unpackPackedUnitVec(gfxWorldVertex->normal);

				if constexpr (sizeof(COD::GfxWorldVertex::uv) == 4)
				{
					vertex.uvs[0] = shared::unpackPackedTexCoords(gfxWorldVertex->uv);
				}
				else
				{
					vertex.uvs[0][0] = gfxWorldVertex->uv[0];
					vertex.uvs[0][1] = 1.0f - gfxWorldVertex->uv[1];
				}

				vertex.vcs[0].r = gfxWorldVertex->color[0];
				vertex.vcs[0].g = gfxWorldVertex->color[1];
				vertex.vcs[0].b = gfxWorldVertex->color[2];
				vertex.vcs[0].a = gfxWorldVertex->color[3];

				surface.vertices.push_back(vertex);
			}

			result.surfaces.push_back(surface);

			progress++;
		}

		for (auto& materialName : materialNameTable)
		{
			result.materials.push_back(codshared::getMaterialByName<COD>(materialName));
		}

		progress.done = true;

		return result;
	}

	template<typename COD>
	bool exportMap(bool overwrite, bool combineSurfaces, bool mergeSurfaces, bool mergeXModels, map_progress& progress)
	{
		progress.reset();

		std::string mapName = codshared::getMapName<COD>();
		std::string outputFileName = mapName + "." + COD::EXTENSION_MAP;
		std::filesystem::path outputFilePath = COD::DIRECTORY / MAIN_DIRECTORY / outputFileName;

		std::filesystem::create_directories(outputFilePath.parent_path());
		if (!std::filesystem::exists(outputFilePath.parent_path()))
		{
#ifdef _DEBUG
			printf("Failed to create directory: %s!\n", outputFilePath.parent_path().string().c_str());
			printf("Failed to export map!\n");
#endif
			return false;
		}

		if (std::filesystem::exists(outputFilePath) && !overwrite)
		{
#ifdef _DEBUG
			printf("Skipped exporting map: %s already exists.\n", outputFileName.c_str());
#endif
			return false;
		}

		COD::pauseDemo();

		World world = getWorld<COD>(mapName, progress.read);

		if (mergeSurfaces)
		{
			progress.mergeSurfaces.setGoal((size_t)(world.surfaces.size() * 3.5f)); // estimate
			merge::splitSurfaces(world.surfaces, world.materials, progress.mergeSurfaces);
			merge::generateAABBs(world.surfaces);
			merge::mergeSurfaces(world.surfaces, progress.mergeSurfaces);
			merge::sortMaterials(world.surfaces, world.materials, progress.mergeSurfaces);
			progress.mergeSurfaces.done = true;
		}

		if (combineSurfaces)
		{
			progress.combineSurfaces.setGoal(world.surfaces.size());
			merge::combineSurfaces(world.surfaces, progress.combineSurfaces);
			progress.combineSurfaces.done = true;
		}

		if (mergeXModels)
		{
			progress.mergeXModels.setGoal(world.models.size());
			for (auto& model : world.models)
			{
				merge::merge(model.xmodel.surfaces, world.materials);
				progress.mergeXModels++;
			}
			progress.mergeXModels.done = true;
		}

		std::ofstream outputFile(outputFilePath, std::ios::binary);

		uint64_t timeStamp = std::time(nullptr);
		util::write(outputFile, timeStamp);
		util::write(outputFile, FORMATVERSION);
		util::write(outputFile, util::getHWID());
		util::write(outputFile, (uint8_t)COD::GAME_ID);
		world.write(outputFile, progress.write);
		outputFile.close();

		std::unordered_set<codshared::ExportImage> images;
		images.insert({ world.sky.skyTexture.name, codshared::ExportOptions::EO_CUBEMAP });

		for (auto& material : world.materials)
		{
			for (uint8_t i = 0; i < material.textureCount; i++)
			{
				codshared::ExportOptions options = codshared::ExportOptions::EO_NONE;
				if (material.textures[i].type == codshared::TextureType::TT_NORMAL)
				{
					options = codshared::ExportOptions::EO_NORMAL;
				}
				if (material.textures[i].isCubemap)
				{
					options = codshared::ExportOptions::EO_CUBEMAP;
				}

				images.insert({ material.textures[i].name, options });
			}
		}

		codshared::exportImages<COD>(images, COD::DIRECTORY / TEXTURE_DIRECTORY, progress.exportImages);

		COD::resumeDemo();

		return true;
	}
};
