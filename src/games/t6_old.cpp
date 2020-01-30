#ifdef UNDEFINED //X86
#include "../stdafx.hpp"
#include "../codmap.hpp"
#include "t6.hpp"

namespace T6
{
	const uint32_t HIGHEST_LOD = 0;

	const std::map<SemanticName, Codmap::TextureType> semanticToTextureType =
	{
		{ TS_2D,			Codmap::TEXTURE_UNKNOWN },
		{ TS_FUNCTION,		Codmap::TEXTURE_UNKNOWN },
		{ TS_COLOR_MAP,		Codmap::TEXTURE_COLOR },
		{ TS_UNUSED_1,		Codmap::TEXTURE_UNKNOWN },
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

	void load(GfxWorld* gfxWorld, Codmap::World* outWorld);

	typedef void* (__cdecl* DB_FindXAssetHeader_t)(XAssetType type, const char* name);
	DB_FindXAssetHeader_t DB_FindXAssetHeader = (DB_FindXAssetHeader_t)0x489570;

	dvar_s* Dvar_FindVar(const char* dvar)
	{
		typedef dvar_s* (__cdecl* Dvar_FindVar_t)();
		Dvar_FindVar_t Dvar_FindVar_Internal = (Dvar_FindVar_t)0x56B5D0;

		__asm mov edi, dvar
		return Dvar_FindVar_Internal();
	}

	void main()
	{
		std::string mapname = Dvar_FindVar("mapname")->current.string;

		if (mapname == "")
		{
			printf("ERROR: No map found!\nPlease load a map before loading the map exporter.\n\nPress any key to exit...");
			getchar();
			return;
		}

		GfxWorld* gameWorld = (GfxWorld*)DB_FindXAssetHeader(XAssetType::GFXWORLD, util::va("maps/mp/%s.d3dbsp", mapname.c_str()));

#ifdef DEBUG
		printf("GfxWorld: %p\n", (void*)gameWorld);
		getchar();
#endif

		Codmap::World* world = new Codmap::World;
		load(gameWorld, world);

		Codmap::exportCodmap(*world);

		delete world;
	}

	void load(GfxWorld* gfxWorld, Codmap::World* outWorld)
	{

	}
};

#endif