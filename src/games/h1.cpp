#ifndef X86
#include "../stdafx.hpp"
#include "../codmap.hpp"
#include "h1.hpp"

namespace H1
{
	const uint32_t HIGHEST_LOD = 0;

	void load(GfxWorld* gfxWorld, Codmap::World* outWorld);

	const std::map<SemanticName, Codmap::TextureType> semanticToTextureType =
	{
		{ TS_2D,				Codmap::TEXTURE_UNKNOWN },
		{ TS_FUNCTION,			Codmap::TEXTURE_UNKNOWN },
		{ TS_COLOR_MAP,			Codmap::TEXTURE_COLOR },
		{ TS_UNUSED_1,			Codmap::TEXTURE_UNKNOWN },
		{ TS_UNUSED_2,			Codmap::TEXTURE_UNKNOWN },
		{ TS_NORMAL_MAP,		Codmap::TEXTURE_NORMAL },
		{ TS_UNUSED_3,			Codmap::TEXTURE_UNKNOWN },
		{ TS_UNUSED_4,			Codmap::TEXTURE_UNKNOWN },
		{ TS_SPECULAR_MAP,		Codmap::TEXTURE_SPECULAR },
		{ TS_UNUSED_5,			Codmap::TEXTURE_UNKNOWN },
		{ TS_UNUSED_6,			Codmap::TEXTURE_UNKNOWN },
		{ TS_WATER_MAP,			Codmap::TEXTURE_WATER },
		{ TS_HEIGHT_MAP,		Codmap::TEXTURE_HEIGHT },
		{ TS_UNKNOWN_1,			Codmap::TEXTURE_UNKNOWN },
		{ TS_ENVBRDFLUT_MAP,	Codmap::TEXTURE_UNKNOWN },
		{ TS_OCCLUSION_MAP,		Codmap::TEXTURE_OCCLUSION },
	};

	const std::map<MapType, Codmap::MapType> mapTypeToMapType =
	{
		{ MAPTYPE_NONE,		Codmap::MAP_NONE },
		{ MAPTYPE_INVALID1, Codmap::MAP_NONE },
		{ MAPTYPE_INVALID2, Codmap::MAP_NONE },
		{ MAPTYPE_2D,		Codmap::MAP_2D },
		{ MAPTYPE_3D,		Codmap::MAP_3D },
		{ MAPTYPE_CUBE,		Codmap::MAP_CUBE },
		{ MAPTYPE_COUNT,	Codmap::MAP_NONE },
	};

	typedef void* (__fastcall* DB_FindXAssetHeader_t)(uint32_t type, const char* name, uint32_t allowCreateDefault);
	typedef dvar_s* (__fastcall* Dvar_FindVar_t)(const char* dvar);
	//typedef uint64_t (__fastcall* SL_GetCanonicalString_t)(const char* string);

	Dvar_FindVar_t Dvar_FindVar;
	DB_FindXAssetHeader_t DB_FindXAssetHeader;

	uintptr_t* assetPool;
	uint32_t* assetPoolSizes;

	void main()
	{
		uint64_t baseAddress = (uint64_t)GetModuleHandle(NULL);

		Dvar_FindVar = (Dvar_FindVar_t)(baseAddress + 0x183E70);
		DB_FindXAssetHeader = (DB_FindXAssetHeader_t)(baseAddress + 0x3950E0);
		assetPool = (uintptr_t*)(baseAddress + 0x10B4460);
		assetPoolSizes = (uint32_t*)(baseAddress + 0x10B3C80);

		//SL_GetCanonicalString_t SL_GetCanonicalString = (SL_GetCanonicalString_t)(baseAddress + 0x504A20);

		/*char* testString = new char[64];

		ZeroMemory(testString, 64);
		lstrcpynA(testString, "angles", 6);

		uint64_t test = SL_GetCanonicalString("angles");

		delete testString;

		printf("%llu, %p\n", test, (void*)test);*/

		std::string mapname = Dvar_FindVar("mapname")->current.string;

		if (mapname == "")
		{
			printf("ERROR: No map found!\nPlease load a map before loading the map exporter.\n");
			return;
		}

		GfxWorld* gameWorld = (GfxWorld*)DB_FindXAssetHeader(XAssetType::GFXWORLD, Util::va("maps/mp/%s.d3dbsp", mapname.c_str()), 0);

#ifdef DEBUG
		printf("GfxWorld: %p\n", gameWorld);
		getchar();

		GfxImage* image3 = (GfxImage*)DB_FindXAssetHeader(XAssetType::IMAGE, "h1_cinderblock_brick_04_nml", 0);
		printf("GfxImage: %p\n", image3);
		getchar();

		for (uint32_t i = 0; i < assetPoolSizes[XAssetType::IMAGE]; i++)
		{
			GfxImage* image = &((GfxImage*)(assetPool[XAssetType::IMAGE] + 8))[i];

			if (image->name && std::string(image->name) == "h1_cinderblock_brick_04_nml")
			{
				printf("image: %p %s %i %i\n", image, image->name, image->dimensions[0], image->dimensions[1]);
			}
		}

		printf("finished\n");
		getchar();
#endif

		Codmap::World* world = new Codmap::World;
		load(gameWorld, world);

		Codmap::exportCodmap(*world);

		delete world;
	}

	void load(GfxWorld* gfxWorld, Codmap::World* outWorld)
	{
		// name + sky

		outWorld->game = Codmap::GameID::H1;
		outWorld->name = gfxWorld->baseName;

		/*outWorld->sky.sunIntensity = gfxWorld->sunParams.sunLight;
		memcpy(outWorld->sky.sunRotation, gfxWorld->sunParams.angles, sizeof(float) * 3);
		memcpy(outWorld->sky.sunColor, gfxWorld->sunParams.sunColor, sizeof(float) * 3);

		outWorld->sky.skyTexture.d3dTexture.cubemap = gfxWorld->skyImage->texture.cubemap;
		outWorld->sky.skyTexture.name = gfxWorld->skyImage->name;
		outWorld->sky.skyTexture.type = (Codmap::TextureType)gfxWorld->skyImage->mapType;*/

		// materials

		std::vector<Material*> materials;
		std::unordered_set<Material*> materialSet;

		for (uint32_t i = 0; i < gfxWorld->surfaceCount; i++)
		{
			materialSet.insert(gfxWorld->surfaces[i].material);
		}

		for (uint32_t i = 0; i < gfxWorld->modelCount; i++)
		{
			for (uint8_t j = 0; j < gfxWorld->models[i].model->surfaceCount; j++)
			{
				materialSet.insert(gfxWorld->models[i].model->materials[j]);
			}
		}

		outWorld->materials.resize(materialSet.size());
		materials.resize(materialSet.size());
		std::copy(materialSet.begin(), materialSet.end(), materials.begin());
		std::sort(materials.begin(), materials.end(), Util::pointerCompare);

		std::map<SemanticName, std::vector<const char*>> semanticsSet;

		for (uint32_t i = 0; i < (uint32_t)materials.size(); i++)
		{
			Codmap::Material material;

			material.name = std::string(materials[i]->name);
			material.sortKey = materials[i]->sortKey;
			material.bitFlags = materials[i]->surfaceTypeBits;

			material.textureCount = materials[i]->textureCount;
			for (uint8_t j = 0; j < materials[i]->textureCount; j++)
			{
				auto thing = semanticsSet.find(materials[i]->textures[j].semantic);
				if (thing == semanticsSet.end())
				{
					semanticsSet.insert(std::pair<SemanticName, std::vector<const char*>>(materials[i]->textures[j].semantic, { materials[i]->textures[j].info.image->name }));
				}
				else
				{
					semanticsSet[thing->first].push_back(materials[i]->textures[j].info.image->name);
				}
				
				auto type = semanticToTextureType.find(materials[i]->textures[j].semantic);
				if (type == semanticToTextureType.end())
				{
					//printf("unknown semantic: %i, texture name: %s\n", materials[i]->textures[j].semantic, materials[i]->textures[j].info.image->name);
				}
				else
				{
					material.textures[j].textureType = type->second;
				}

				GfxImage* image;
				switch (materials[i]->textures[j].semantic)
				{
					case SemanticName::TS_COLOR_MAP:
					case SemanticName::TS_NORMAL_MAP:
					case SemanticName::TS_SPECULAR_MAP:
						image = (GfxImage*)DB_FindXAssetHeader(XAssetType::IMAGE, materials[i]->textures[j].info.image->name, 0);

						material.textures[j].name = image->name;
						material.textures[j].d3dTexture.d3d11map = image->texture.map;
						material.textures[j].mapType = mapTypeToMapType.find(image->mapType)->second;
						break;

					case SemanticName::TS_WATER_MAP:
						material.textures[j].name = materials[i]->textures[j].info.water->map->image->name;
						material.textures[j].d3dTexture.d3d11map = materials[i]->textures[j].info.water->map->image->texture.map;
						material.textures[j].mapType = mapTypeToMapType.find(materials[i]->textures[j].info.water->map->image->mapType)->second;
						break;
				}
			}

			outWorld->materials[i] = material;
		}

		// xmodels

		std::vector<XModel*> xmodels;
		std::unordered_set<XModel*> xmodelSet;

		for (uint32_t i = 0; i < (uint32_t)gfxWorld->modelCount; i++)
			xmodelSet.insert(gfxWorld->models[i].model);

		xmodels.resize(xmodelSet.size());
		std::copy(xmodelSet.begin(), xmodelSet.end(), xmodels.begin());
		std::sort(xmodels.begin(), xmodels.end(), Util::pointerCompare);

		outWorld->xmodels.resize(xmodels.size());
		for (uint32_t i = 0; i < (uint32_t)xmodels.size(); i++)
		{
			outWorld->xmodels[i].name = xmodels[i]->name;

			// surfaces

			outWorld->xmodels[i].surfaces.resize(xmodels[i]->modelLods[HIGHEST_LOD].surfaceCount);
			for (uint16_t j = 0; j < xmodels[i]->modelLods[HIGHEST_LOD].surfaceCount; j++)
			{
				uint16_t surfaceIndex = xmodels[i]->modelLods[HIGHEST_LOD].firstSurface + j;
				XSurface* surface = &xmodels[i]->modelLods[HIGHEST_LOD].surfaces[surfaceIndex];
				
				// vertices

				outWorld->xmodels[i].surfaces[j].vertices.resize(surface->vertCount);
				for (uint16_t k = 0; k <surface->vertCount; k++)
				{
					Codmap::Vertex vertex;

					memcpy(vertex.pos,surface->verts[k].pos, sizeof(float) * 3);
					Util::unpackPackedUnitVec_C(vertex.normal, surface->verts[k].normal);
					Util::unpackPackedTexCoords(vertex.uvs[0].pos, surface->verts->uv);
					memcpy(vertex.colors[0], surface->verts[k].color, sizeof(uint8_t) * 4);

					outWorld->xmodels[i].surfaces[j].vertices[k] = vertex;
				}

				// faces

				outWorld->xmodels[i].surfaces[j].faces.resize(surface->triCount);
				for (uint16_t k = 0; k < surface->triCount; k++)
				{
					Codmap::Face face;

					face.indices[0] = surface->triIndices[k * 3 + 0];
					face.indices[1] = surface->triIndices[k * 3 + 1];
					face.indices[2] = surface->triIndices[k * 3 + 2];

					outWorld->xmodels[i].surfaces[j].faces[k] = face;
				}

				// material

				for (uint32_t k = 0; k < materials.size(); k++)
				{
					if (materials[k] == xmodels[i]->materials[surfaceIndex])
					{
						outWorld->xmodels[i].surfaces[j].materialCount = 1;
						outWorld->xmodels[i].surfaces[j].materialIndices[0] = k;
						break;
					}
				}
			}

			// instances

			for (uint32_t j = 0; j < (uint32_t)gfxWorld->modelCount; j++)
			{
				if (gfxWorld->models[j].model == xmodels[i])
				{
					Codmap::XModelInstance instance;

					memcpy(instance.pos, gfxWorld->models[j].origin, sizeof(float) * 3);
					Util::matrixToEuler(gfxWorld->models[j].rotation, instance.rot);
					instance.scale = gfxWorld->models[j].scale;

					outWorld->xmodels[i].instances.push_back(instance);
				}
			}
		}

		// surfaces

		outWorld->surfaces.resize(gfxWorld->surfaceCount);
		for (uint32_t i = 0; i < gfxWorld->surfaceCount; i++)
		{
			// vertices

			std::vector<uint16_t> vertexIndices;
			for (uint16_t j = 0; j < gfxWorld->surfaces[i].triCount * 3; j++)
			{
				if (std::find(vertexIndices.begin(), vertexIndices.end(), gfxWorld->indices[gfxWorld->surfaces[i].baseIndex + j]) == vertexIndices.end())
				{
					vertexIndices.push_back(gfxWorld->indices[gfxWorld->surfaces[i].baseIndex + j]);
				}
			}

			outWorld->surfaces[i].vertices.resize(vertexIndices.size());
			for (uint32_t j = 0; j < (uint32_t)vertexIndices.size(); j++)
			{
				Codmap::Vertex vertex;
				uint32_t index = vertexIndices[j] + gfxWorld->surfaces[i].firstVertex;

				memcpy(vertex.pos, gfxWorld->vertices[index].pos, sizeof(float) * 3);
				Util::unpackPackedUnitVec_C(vertex.normal, gfxWorld->vertices[index].normal);
				vertex.uvs[0].pos[0] = gfxWorld->vertices[index].uv[0];
				vertex.uvs[0].pos[1] = 1.0f - gfxWorld->vertices[index].uv[1];
				memcpy(vertex.colors[0], gfxWorld->vertices[index].color, sizeof(uint8_t) * 4);

				outWorld->surfaces[i].vertices[j] = vertex;
			}

			// faces

			outWorld->surfaces[i].faces.resize(gfxWorld->surfaces[i].triCount);
			for (uint16_t j = 0; j < gfxWorld->surfaces[i].triCount; j++)
			{
				Codmap::Face face;

				uint32_t index = gfxWorld->surfaces[i].baseIndex + j * 3;

				face.indices[0] = (uint32_t)(std::find(vertexIndices.begin(), vertexIndices.end(), gfxWorld->indices[index + 0]) - vertexIndices.begin());
				face.indices[1] = (uint32_t)(std::find(vertexIndices.begin(), vertexIndices.end(), gfxWorld->indices[index + 1]) - vertexIndices.begin());
				face.indices[2] = (uint32_t)(std::find(vertexIndices.begin(), vertexIndices.end(), gfxWorld->indices[index + 2]) - vertexIndices.begin());

				outWorld->surfaces[i].faces[j] = face;
			}

			// material

			for (uint32_t j = 0; j < materials.size(); j++)
			{
				if (materials[j] == gfxWorld->surfaces[i].material)
				{
					outWorld->surfaces[i].materialCount = 1;
					outWorld->surfaces[i].materialIndices[0] = j;
					break;
				}
			}
		}

		/*std::ofstream testFile;
		testFile.open("C:\\Users\\Max\\Desktop\\semantics.txt");

		for (auto pair : semanticsSet)
		{
			Util::write(testFile, std::string(Util::va("==============: SEMANTIC %i ==============\n", pair.first)));
			for (auto name : pair.second)
				Util::write(testFile, std::string(Util::va("%s\n", name)));
		}

		testFile.close();*/
	}
}
#endif
