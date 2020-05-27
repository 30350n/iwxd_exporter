#include <stdafx.hpp>
#include <util/memory.hpp>
#include <exporter/coddemo.hpp>
#include "t6.hpp"

uintptr_t T6::Dvar_FindVar_Address;
uintptr_t T6::CG_DObjGetWorldBoneMatrix_Address;
uintptr_t T6::DB_FindXAssetHeader_Address;
uintptr_t T6::CL_RunOncePerClientFrame_Address;
uintptr_t T6::CG_CalcFov_Address;
uintptr_t T6::SL_ConvertToString_Address;
uintptr_t T6::Cbuf_AddText_Address;
uintptr_t T6::Com_GetClientDObj_Address;

void** T6::DB_XAssetPool;
T6::GfxImage* T6::g_GfxImagePool;

bool T6::init(HMODULE game_hModule)
{
	Dvar_FindVar_Address = memory::findPattern(game_hModule, { 0x563A70, "8B 44 24 04 85 C0 74 ?? 80 38 00 74 ?? E9", 0, false, true });
	DB_FindXAssetHeader_Address = memory::findPattern(game_hModule, { 0x6F9030, "81 EC 84 00 00 00 53 55 56 8B B4 24 98 00 00 00", 0, false, true });
	SL_ConvertToString_Address = memory::findPattern(game_hModule, { 0x422D10, "8B 44 24 04 85 C0 74 ?? 8B 0D ?? ?? ?? ?? 8D 04 40", 0, false, true });
	Cbuf_AddText_Address = memory::findPattern(game_hModule, { 0x5C6F10, "6A 33 E8 ?? ?? ?? ?? 8B 4C 24 0C", 0, false, true });
	Com_GetClientDObj_Address = memory::findPattern(game_hModule, { 0x4DA190, "8B 4C 24 08 8B 44 24 04 69 C9 01 07 00 00", 0, false, true });
	
	DB_XAssetPool = (void**)memory::findPattern(game_hModule, { 0x7FD368, "51 8B 44 24 08 8B 0C 85", 8, true, true });

	g_GfxImagePool = (GfxImage*)((uintptr_t)(DB_XAssetPool[XAssetType::IMAGE]) + 4);

	// initialize asset handler
	assetHandler.init();

	return true;
}

void T6::cleanup()
{

}

float T6::getCameraFov()
{
	return 0.0f;
	//return cameraFov;
}

Vector3 T6::getCameraPosition()
{
	return Vector3();
	//return refdef->position;
}

Vector3 T6::getCameraRotation()
{
	return Vector3();
	//return util::cameraMatrixToEuler(refdef->viewmatrix);
}

std::string T6::getDemoName()
{
	return Dvar_FindVar("demoname")->current.string;
}

void T6::pauseDemo()
{

}

void T6::resumeDemo()
{

}

T6::GfxWorldVertex* T6::getVertex(GfxWorld* world, GfxSurface* surface, uint16_t index)
{
	return (GfxWorldVertex*)((uint8_t*)world->vertices + surface->vertexOffset + sizeof(GfxWorldVertex) * index);
}

Vector3 T6::unpackPackedUnitVec(const uint32_t packed)
{
	return shared::unpackPackedUnitVec_B(packed);
}

void T6::loadImageAssets()
{
	for (uint32_t i = 0; i < 0x1500; i++)
	{
		auto image = g_GfxImagePool[i];
		if (image.name && image.hash)
		{
			printf("caching image %s 0x%X\n", image.name, image.hash);
			assetHandler.addAssetName(image.name, image.hash);
		}
	}
}

T6::DObj* T6::Com_GetClientDObj(uint32_t entityID)
{
	typedef DObj* (__cdecl* Com_GetClientDObj_t)(int handle, int localClientNum);
	Com_GetClientDObj_t Com_GetClientDObj_Internal = (Com_GetClientDObj_t)Com_GetClientDObj_Address;

	return Com_GetClientDObj_Internal(entityID, 0);
}

std::string T6::SL_ConvertToString(uint16_t index)
{
	typedef char* (__cdecl* SL_ConvertToString_t)(int index);
	SL_ConvertToString_t SL_ConvertToString_Internal = (SL_ConvertToString_t)SL_ConvertToString_Address;

	return SL_ConvertToString_Internal(index);
}

T6::dvar_t* T6::Dvar_FindVar(std::string name)
{
	typedef dvar_t* (__cdecl* Dvar_FindVar_t)(const char* name);
	Dvar_FindVar_t Dvar_FindVar_Internal = (Dvar_FindVar_t)Dvar_FindVar_Address;

	return Dvar_FindVar_Internal(name.c_str());
}

void* T6::DB_FindXAssetHeader(XAssetType type, std::string name)
{
	typedef void* (__cdecl* DB_FindXAssetHeader_t)(XAssetType type, const char* name, char a3, int a4);
	DB_FindXAssetHeader_t DB_FindXAssetHeader_Internal = (DB_FindXAssetHeader_t)DB_FindXAssetHeader_Address;

	return DB_FindXAssetHeader_Internal(type, name.c_str(), 1, -1);
}

void T6::Cbuf_AddText(std::string command)
{
	typedef void (__cdecl* Cbuf_AddText_t)(int clientNum, const char* text);
	Cbuf_AddText_t Cbuf_AddText_Internal = (Cbuf_AddText_t)Cbuf_AddText_Address;

	return Cbuf_AddText_Internal(0, command.c_str());
}

const std::map<T6::SemanticName, codshared::TextureType> T6::semanticToTextureType =
{
	{ SemanticName::TS_COLOR_MAP, codshared::TextureType::TT_COLOR },
	{ SemanticName::TS_NORMAL_MAP, codshared::TextureType::TT_NORMAL },
	{ SemanticName::TS_SPECULAR_MAP, codshared::TextureType::TT_SPECULAR },
	{ SemanticName::TS_OCCLUSION_MAP, codshared::TextureType::TT_OCCLUSION },
	{ SemanticName::TS_WATER_MAP, codshared::TextureType::TT_WATER },
};
