#ifdef UNDEFINED //X86
#include "../stdafx.hpp"
#include "../codmap.hpp"
#include "../merge.hpp"
#include "iw5.hpp"

namespace IW5
{
	const uint32_t HIGHEST_LOD = 0;

	const std::map<SemanticName, Codmap::TextureType> semanticToTextureType =
	{
		{ TS_2D,			Codmap::TEXTURE_UNKNOWN },
		{ TS_FUNCTION,		Codmap::TEXTURE_UNKNOWN },
		{ TS_COLOR_MAP,		Codmap::TEXTURE_COLOR },
		{ TS_DETAIL_MAP,		Codmap::TEXTURE_UNKNOWN },
		{ TS_UNUSED_2,		Codmap::TEXTURE_UNKNOWN },
		{ TS_NORMAL_MAP,	Codmap::TEXTURE_NORMAL },
		{ TS_UNUSED_3,		Codmap::TEXTURE_UNKNOWN },
		{ TS_UNUSED_4,		Codmap::TEXTURE_UNKNOWN },
		{ TS_SPECULAR_MAP,	Codmap::TEXTURE_SPECULAR },
		{ TS_UNUSED_5,		Codmap::TEXTURE_UNKNOWN },
		{ TS_UNUSED_6,		Codmap::TEXTURE_UNKNOWN },
		{ TS_WATER_MAP,		Codmap::TEXTURE_WATER },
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

	typedef void* (__cdecl * DB_FindXAssetHeader_t)(int type, const char* name, int one);
	DB_FindXAssetHeader_t DB_FindXAssetHeader = (DB_FindXAssetHeader_t)0x4CA620;

	typedef dvar_t* (__cdecl * Dvar_FindVar_t)(const char* name);
	Dvar_FindVar_t Dvar_FindVar = (Dvar_FindVar_t)0x5BDCC0;

	std::uint32_t sunDataAddress = 0x96C320;

	void load(GfxWorld* gfxWorld, Codmap::World* outWorld);

	void main()
	{
		std::string mapname = Dvar_FindVar("mapname")->current.string;

		if (mapname == "")
		{
			printf("ERROR: No map found!\nPlease load a map before loading the map exporter.\n\nPress any key to exit...");
			getchar();
			return;
		}

		GfxWorld* gameWorld = (GfxWorld*)DB_FindXAssetHeader(0x15, util::va("maps/mp/%s.d3dbsp", mapname.c_str()), 1);

#ifdef DEBUG
		printf("GfxWorld: %p\n", (void*)gameWorld);
		getchar();
#endif

		Codmap::World* world = new Codmap::World;
		load(gameWorld, world);

#ifdef USE_MERGE
		Merge::mergeWorld(*world);
#endif

		Codmap::exportCodmap(*world);

		delete world;
	}

	void load(GfxWorld* gfxWorld, Codmap::World* outWorld)
	{
		outWorld->game = Codmap::GameID::IW5;
		outWorld->name = gfxWorld->baseName;

		outWorld->sky.sunIntensity = 1.0f;
		memcpy(outWorld->sky.sunRotation, (void*)(sunDataAddress + 0x5C), sizeof(float) * 3);
		memcpy(outWorld->sky.sunColor, (void*)(sunDataAddress + 0x50), sizeof(float) * 3);

		// materials

		std::vector<Material*> materials;
		std::unordered_set<Material*> materialSet;

		for (uint32_t i = 0; i < gfxWorld->surfaceCount; i++)
		{
			materialSet.insert(gfxWorld->surfaces[i].material);
		}

		for (uint32_t i = 0; i < gfxWorld->modelCount; i++)
		{
			for (uint8_t j = 0; j < gfxWorld->models[i].model->numSurfaces; j++)
			{
				materialSet.insert(gfxWorld->models[i].model->materials[j]);
			}
		}

		outWorld->materials.resize(materialSet.size());
		materials.resize(materialSet.size());
		std::copy(materialSet.begin(), materialSet.end(), materials.begin());
		std::sort(materials.begin(), materials.end(), util::pointerCompare);


		for (uint32_t i = 0; i < (uint32_t)materials.size(); i++)
		{
			Codmap::Material material;

			material.name = std::string(materials[i]->name);
			material.sortKey = materials[i]->sortKey;
			material.bitFlags = materials[i]->surfaceTypeBits;

			material.textureCount = materials[i]->textureCount;
			for (uint8_t j = 0; j < materials[i]->textureCount; j++)
			{
#ifdef DEBUG
				if (materials[i]->textureTable[j].semantic == TS_UNUSED_2 || 
					materials[i]->textureTable[j].semantic == TS_UNUSED_3 || 
					materials[i]->textureTable[j].semantic == TS_UNUSED_4 || 
					materials[i]->textureTable[j].semantic == TS_UNUSED_5 || 
					materials[i]->textureTable[j].semantic == TS_UNUSED_6)
				{
					printf("%s has unused semantic %i\n", materials[i]->textureTable[j].image->name, materials[i]->textureTable[j].semantic);
				}
#endif

				material.textures[j].textureType = semanticToTextureType.find(materials[i]->textureTable[j].semantic)->second;

				switch (materials[i]->textureTable[j].semantic)
				{
				case SemanticName::TS_COLOR_MAP:
				case SemanticName::TS_NORMAL_MAP:
				case SemanticName::TS_SPECULAR_MAP:
					material.textures[j].name = materials[i]->textureTable[j].image->name;
					material.textures[j].d3dTexture.d3d9basemap = materials[i]->textureTable[j].image->texture.basemap;
					material.textures[j].mapType = mapTypeToMapType.find(materials[i]->textureTable[j].image->mapType)->second;
					break;

				case SemanticName::TS_WATER_MAP:
					material.textures[j].name = materials[i]->textureTable[j].water->image->name;
					material.textures[j].d3dTexture.d3d9basemap = materials[i]->textureTable[j].water->image->texture.basemap;
					material.textures[j].mapType = mapTypeToMapType.find(materials[i]->textureTable[j].water->image->mapType)->second;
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
		std::sort(xmodels.begin(), xmodels.end(), util::pointerCompare);

		outWorld->xmodels.resize(xmodels.size());
		for (uint32_t i = 0; i < (uint32_t)xmodels.size(); i++)
		{
			outWorld->xmodels[i].name = xmodels[i]->name;

			// surfaces
			outWorld->xmodels[i].surfaces.resize(xmodels[i]->lods[HIGHEST_LOD].surfaces->xSurfacesCount);
			for (uint16_t j = 0; j < xmodels[i]->lods[HIGHEST_LOD].surfaces->xSurfacesCount; j++)
			{
				ModelSurface* surface = (ModelSurface*)DB_FindXAssetHeader(0x03, xmodels[i]->lods[HIGHEST_LOD].surfaces->name, 1);

				// vertices

				uint16_t surfaceIndex = j;
				XSurface* inputSurface = &surface->xSurface[surfaceIndex];

				outWorld->xmodels[i].surfaces[surfaceIndex].vertices.resize(inputSurface->vertCount);
				for (uint16_t k = 0; k < inputSurface->vertCount; k++)
				{
					Codmap::Vertex vertex;

					memcpy(vertex.pos, inputSurface->vertices[k].xyz, sizeof(float) * 3);
					util::unpackPackedUnitVec_A(vertex.normal, inputSurface->vertices[k].normal);
					util::unpackPackedTexCoords(vertex.uvs[0].pos, inputSurface->vertices[k].texCoord);
					memcpy(vertex.colors[0], inputSurface->vertices[k].color, sizeof(uint8_t) * 4);

					outWorld->xmodels[i].surfaces[j].vertices[k] = vertex;
				}

				// faces

				outWorld->xmodels[i].surfaces[surfaceIndex].faces.resize(inputSurface->triCount);
				for (uint16_t k = 0; k < inputSurface->triCount; k++)
				{
					Codmap::Face face;

					face.indices[0] = inputSurface->triIndices[k * 3 + 0];
					face.indices[1] = inputSurface->triIndices[k * 3 + 1];
					face.indices[2] = inputSurface->triIndices[k * 3 + 2];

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

					memcpy(instance.pos, gfxWorld->models[j].placement.origin, sizeof(float) * 3);
					util::matrixToEuler(gfxWorld->models[j].placement.rotation, instance.rot);
					instance.scale = gfxWorld->models[j].placement.scale;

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
			for (uint16_t j = 0; j < gfxWorld->surfaces[i].tris.triCount * 3; j++)
			{
				if (std::find(vertexIndices.begin(), vertexIndices.end(), gfxWorld->indices[gfxWorld->surfaces[i].tris.baseIndex + j]) == vertexIndices.end())
				{
					vertexIndices.push_back(gfxWorld->indices[gfxWorld->surfaces[i].tris.baseIndex + j]);
				}
			}

			outWorld->surfaces[i].vertices.resize(vertexIndices.size());
			for (uint32_t j = 0; j < (uint32_t)vertexIndices.size(); j++)
			{
				Codmap::Vertex vertex;
				uint32_t index = vertexIndices[j] + gfxWorld->surfaces[i].tris.firstVertex;

				memcpy(vertex.pos, gfxWorld->vertices[index].xyz, sizeof(float) * 3);
				util::unpackPackedUnitVec_A(vertex.normal, gfxWorld->vertices[index].normal);
				vertex.uvs[0].pos[0] = gfxWorld->vertices[index].texCoord[0];
				vertex.uvs[0].pos[1] = 1.0f - gfxWorld->vertices[index].texCoord[1];
				vertex.colors[0][0] = gfxWorld->vertices[index].color[3];
				vertex.colors[0][1] = gfxWorld->vertices[index].color[3];
				vertex.colors[0][2] = gfxWorld->vertices[index].color[3];
				vertex.colors[0][3] = gfxWorld->vertices[index].color[3];

				outWorld->surfaces[i].vertices[j] = vertex;
			}

			// faces

			outWorld->surfaces[i].faces.resize(gfxWorld->surfaces[i].tris.triCount);
			for (uint16_t j = 0; j < gfxWorld->surfaces[i].tris.triCount; j++)
			{
				Codmap::Face face;

				uint32_t index = gfxWorld->surfaces[i].tris.baseIndex + j * 3;

				face.indices[0] = std::find(vertexIndices.begin(), vertexIndices.end(), gfxWorld->indices[index + 0]) - vertexIndices.begin();
				face.indices[1] = std::find(vertexIndices.begin(), vertexIndices.end(), gfxWorld->indices[index + 1]) - vertexIndices.begin();
				face.indices[2] = std::find(vertexIndices.begin(), vertexIndices.end(), gfxWorld->indices[index + 2]) - vertexIndices.begin();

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
	}
}


#endif