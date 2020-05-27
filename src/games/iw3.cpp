#include <stdafx.hpp>
#include <util/memory.hpp>
#include <exporter/coddemo.hpp>
#include "iw3.hpp"

uintptr_t IW3::Dvar_FindVar_Address1;
uintptr_t IW3::Dvar_FindVar_Address2;
uintptr_t IW3::CG_DObjGetWorldBoneMatrix_Address;
uintptr_t IW3::CG_DObjGetWorldTagMatrix_PosOffset_Address;
uintptr_t IW3::DB_FindXAssetHeader_Address;
uintptr_t IW3::CL_RunOncePerClientFrame_Address;
uintptr_t IW3::CG_CalcFov_Address;
uintptr_t IW3::SL_ConvertToString_Address;
uintptr_t IW3::Cbuf_AddText_Address;

uintptr_t IW3::DemoPause_Address;
uint8_t originalDemoPauseBytes[6];

uintptr_t IW3::CG_DrawConnectionInterrupted_Address;
uint8_t originalDrawConnectionInterruptedBytes[3];

uint16_t* IW3::clientDObjMap;
IW3::DObj* IW3::dobjBuf;
IW3::centity* IW3::cg_entities;
IW3::DObj** IW3::cg_weapons;
IW3::WeaponDef** IW3::weaponDefs;
IW3::refdef_t* IW3::refdef;
IW3::clientinfo_t* IW3::clientInfo;
IW3::cg_t* IW3::cg;
char* IW3::demoName;

bool IW3::init(HMODULE game_hModule)
{
	// find patterns

	std::map<uintptr_t*, memory::pattern_t> patternMap =
	{
		{ &Dvar_FindVar_Address1, { 0x56B5D0, "56 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? A1 ?? ?? ?? ?? 85 C0 74 19 8B 35 ?? ?? ?? ?? EB 03 8D 49 00 6A 00 FF D6 8B 0D ?? ?? ?? ?? 85 C9 75 F2 8B C7", 0, false, false } },
		{ &Dvar_FindVar_Address2, { 0x56B5D0, "56 57 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? A1 ?? ?? ?? ?? 85 C0 74 18", 0, false, false } },
		{ &CG_DObjGetWorldBoneMatrix_Address, { 0x4352E0, "83 EC 14 53 8B 1D ?? ?? ?? ?? 55", 0, false, true } },
		{ &CG_DObjGetWorldTagMatrix_PosOffset_Address, { 0x4341D8, "D8 05 ?? ?? ?? ?? D9 5D 00 D9 40 14 D8 05", 2, false, true } },
		{ &DB_FindXAssetHeader_Address, { 0x489570, "55 8B EC 83 E4 F8 51 53 56 33 DB", 0, false, true } },
		{ &CL_RunOncePerClientFrame_Address, { 0x46C8D0, "56 B9 ?? ?? ?? ?? 8B F0", 0, false, true } },
		{ &CG_CalcFov_Address, { 0x450510, "55 8B EC 83 E4 F8 83 EC 08 D9 45 08 DC 0D", 0, false, true } },
		{ &Cbuf_AddText_Address, { 0x4F8D90, "55 56 57 68 ?? ?? ?? ?? 8B F0", 0, false, true } },
		{ &DemoPause_Address, { 0x46C94B, "01 35 ?? ?? ?? ?? 8B C1", 0, false, true } },
		{ &CG_DrawConnectionInterrupted_Address, { 0x42F930, "83 EC 28 80 3D", 0, false, true } },

		{ (uintptr_t*)&SL_ConvertToString_Address, { 0x47DAFC, "8B 15 ?? ?? ?? ?? 8D 0C 40 84 5C 8A 02", 2, true, true } },
		{ (uintptr_t*)&dobjBuf, { 0x4024D3, "81 C7 ?? ?? ?? ?? 75 05", 2, true, true } },
		{ (uintptr_t*)&refdef, { 0x452A84, "BE ?? ?? ?? ?? D9 1C 24 E8 ?? ?? ?? ?? 8D 44 24 18", 1, true, true } },
		{ (uintptr_t*)&clientDObjMap, { 0x4024C2, "0F B7 04 45 ?? ?? ?? ?? 66 85 C0 74 0E 0F BF F8 6B FF 64", 4, true, true } },
		{ (uintptr_t*)&cg_entities, { 0x43FB37, "81 C1 ?? ?? ?? ?? 57 51", 2, true, true } },
		{ (uintptr_t*)&cg_weapons, { 0x43FB54, "81 C2 ?? ?? ?? ?? 57 52 E8", 2, true, true } },
		{ (uintptr_t*)&weaponDefs, { 0x457CB3, "8B 14 9D ?? ?? ?? ?? C6 81", 3, true, true } },
		{ (uintptr_t*)&clientInfo, { 0x4453FC, "81 C7 ?? ?? ?? ?? 51 E8 ?? ?? ?? ?? 83 C4 08", 2, true, true } },
		{ (uintptr_t*)&cg, { 0x43FAFB, "68 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B C3", 1, true, true } },
		{ (uintptr_t*)&demoName, { 0x468AE2, "68 ?? ?? ?? ?? 89 2D ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 44 24 58", 1, true, true } },
	};	

	
	for (auto& pattern : patternMap)
	{
		if (!(*pattern.first = memory::findPattern(game_hModule, pattern.second)) && pattern.second.essential)
		{
			return false;
		}
	}

	if (Dvar_FindVar_Address1)
	{
		Dvar_FindVar = Dvar_FindVar1;
	}
	else if (Dvar_FindVar_Address2)
	{
		Dvar_FindVar = Dvar_FindVar2;
	}
	else
	{
		return false;
	}

	// memory patches
	memcpy_s(originalDemoPauseBytes, sizeof(originalDemoPauseBytes), (void*)DemoPause_Address, 6);
	
	DWORD oldProtect, dummy;
	memcpy_s(originalDrawConnectionInterruptedBytes, sizeof(originalDrawConnectionInterruptedBytes), (void*)CG_DrawConnectionInterrupted_Address, 3);
	VirtualProtect((void*)CG_DrawConnectionInterrupted_Address, 3, PAGE_EXECUTE_READWRITE, &oldProtect);
	*(uint8_t*)(CG_DrawConnectionInterrupted_Address) = memory::RETURN_OPCODE;
	memset((void*)(CG_DrawConnectionInterrupted_Address + 1), memory::NOP_OPCODE, 2);
	VirtualProtect((void*)CG_DrawConnectionInterrupted_Address, 3, oldProtect, &dummy);

	// detour functions
	CL_RunOncePerClientFrame_detour = memory::detourFunction((void*)CL_RunOncePerClientFrame_Address, 6, hkCL_RunOncePerClientFrame);
	CG_CalcFov_detour = memory::detourFunction((void*)CG_CalcFov_Address, 6, hkCG_CalcFov);

	// initialize asset handler
	assetHandler.init();

	// quality of life
	Dvar_FindVar("sv_cheats")->current.enabled = true;
	Dvar_FindVar("cg_fov")->domain.value.min = 5;
	Dvar_FindVar("cg_fov")->domain.value.max = 160;

	return true;
}

void IW3::cleanup()
{
	resumeDemo();

	DWORD oldProtect, dummy;
	VirtualProtect((void*)CG_DrawConnectionInterrupted_Address, 3, PAGE_EXECUTE_READWRITE, &oldProtect);
	memcpy_s((void*)CG_DrawConnectionInterrupted_Address, 3, originalDrawConnectionInterruptedBytes, sizeof(originalDrawConnectionInterruptedBytes));
	VirtualProtect((void*)CG_DrawConnectionInterrupted_Address, 3, oldProtect, &dummy);

	memory::restoreFunction((void*)CL_RunOncePerClientFrame_Address, 6, CL_RunOncePerClientFrame_detour);
	memory::restoreFunction((void*)CG_CalcFov_Address, 6, CG_CalcFov_detour);
}

void* IW3::CL_RunOncePerClientFrame_detour = 0;
__declspec(naked) void IW3::hkCL_RunOncePerClientFrame()
{
	int _eax;
	__asm mov _eax, eax

	__asm pushad
	coddemo::record_frame<IW3>();
	__asm popad
	
	if (coddemo::isRecording)
	{
		__asm mov eax, coddemo::frameTime
	}
	else
	{
		__asm mov eax, _eax
	}

	__asm jmp CL_RunOncePerClientFrame_detour
}

void* IW3::CG_CalcFov_detour = 0;
void IW3::hkCG_CalcFov(float fov)
{
	typedef void (*CG_CalcFov_t)(float fov);
	CG_CalcFov_t CG_CalcFov = (CG_CalcFov_t)CG_CalcFov_detour;
	cameraFov = fov;
	return CG_CalcFov(fov);
}

float IW3::cameraFov;
float IW3::getCameraFov()
{
	return cameraFov;
}

Vector3 IW3::getCameraPosition()
{
	return refdef->position;
}

Vector3 IW3::getCameraRotation()
{
	return util::cameraMatrixToEuler(refdef->viewmatrix);
}

std::string IW3::getDemoName()
{
	return demoName;
}

void IW3::pauseDemo()
{
	DWORD oldProtect, dummy;
	VirtualProtect((void*)DemoPause_Address, 6, PAGE_EXECUTE_READWRITE, &oldProtect);
	memset((void*)DemoPause_Address, memory::NOP_OPCODE, 6);
	VirtualProtect((void*)DemoPause_Address, 6, oldProtect, &dummy);
}

void IW3::resumeDemo()
{
	DWORD oldProtect, dummy;
	VirtualProtect((void*)DemoPause_Address, 6, PAGE_EXECUTE_READWRITE, &oldProtect);
	memcpy_s((void*)DemoPause_Address, 6, originalDemoPauseBytes, sizeof(originalDemoPauseBytes));
	VirtualProtect((void*)DemoPause_Address, 6, oldProtect, &dummy);
}

IW3::GfxWorldVertex* IW3::getVertex(GfxWorld* world, GfxSurface* surface, uint16_t index)
{
	return &world->vertices[surface->firstVertex + index];
}

Vector3 IW3::unpackPackedUnitVec(const uint32_t packed)
{
	return shared::unpackPackedUnitVec_A(packed);
}

IW3::DObj* IW3::Com_GetClientDObj(uint32_t entityID)
{
	uint16_t dobjID = clientDObjMap[entityID];
	return &dobjBuf[dobjID];
}

std::string IW3::SL_ConvertToString(uint16_t index)
{
	if (index)
	{
		return (char*)((*(uintptr_t*)SL_ConvertToString_Address) + 0xC * index + 0x4);
	}

	return "";
}

std::function<IW3::dvar_t * (std::string name)> IW3::Dvar_FindVar;

IW3::dvar_t* IW3::Dvar_FindVar1(std::string name)
{
	typedef dvar_t* (__cdecl* Dvar_FindVar_t)();
	Dvar_FindVar_t Dvar_FindVar_Internal = (Dvar_FindVar_t)Dvar_FindVar_Address1;

	const char* _name = name.c_str();

	__asm mov edi, _name
	return Dvar_FindVar_Internal();
};

IW3::dvar_t* IW3::Dvar_FindVar2(std::string name)
{
	typedef dvar_t* (__cdecl* Dvar_FindVar_t)(const char* name);
	Dvar_FindVar_t Dvar_FindVar_Internal = (Dvar_FindVar_t)Dvar_FindVar_Address2;

	return Dvar_FindVar_Internal(name.c_str());
};

IW3::DObjAnimMat* IW3::CG_DObjGetWorldBoneMatrix_Internal(centity* entity, DObj* dobj, uint32_t boneIndex)
{
	int returnValue = 0;

	__asm
	{
		push boneIndex
		push entity
		mov eax, dobj
		call CG_DObjGetWorldBoneMatrix_Address
		add esp, 0x8
		mov returnValue, eax
	}

	if (returnValue)
	{
		return &dobj->animMats[boneIndex];
	}

	return nullptr;
}

Matrix4x4 IW3::CG_DObjGetWorldBoneMatrix(centity* entity, DObj* dobj, uint32_t boneIndex)
{
	DObjAnimMat* animMat = CG_DObjGetWorldBoneMatrix_Internal(entity, dobj, boneIndex);

	Matrix3x3 rotation;

	const float q00 = animMat->rot[0] * animMat->rot[0] * animMat->weight;
	const float q01 = animMat->rot[0] * animMat->rot[1] * animMat->weight;
	const float q02 = animMat->rot[0] * animMat->rot[2] * animMat->weight;
	const float q03 = animMat->rot[0] * animMat->rot[3] * animMat->weight;
	const float q11 = animMat->rot[1] * animMat->rot[1] * animMat->weight;
	const float q12 = animMat->rot[1] * animMat->rot[2] * animMat->weight;
	const float q13 = animMat->rot[1] * animMat->rot[3] * animMat->weight;
	const float q22 = animMat->rot[2] * animMat->rot[2] * animMat->weight;
	const float q23 = animMat->rot[2] * animMat->rot[3] * animMat->weight;

	rotation[0][0] = 1.0f - (q22 + q11);
	rotation[0][1] = q23 + q01;
	rotation[0][2] = q02 - q13;

	rotation[1][0] = q01 - q23;
	rotation[1][1] = 1.0f - (q22 + q00);
	rotation[1][2] = q12 + q03;

	rotation[2][0] = q02 + q13;
	rotation[2][1] = q12 - q03;
	rotation[2][2] = 1.0f - (q00 + q11);

	Vector3 position = Vector3(animMat->pos) + Vector3(*(float**)CG_DObjGetWorldTagMatrix_PosOffset_Address);

	return util::MatrixFromCodData(position, rotation);
}

void* IW3::DB_FindXAssetHeader(XAssetType type, std::string name)
{
	typedef void* (__cdecl* DB_FindXAssetHeader_t)(XAssetType type, const char* name);
	DB_FindXAssetHeader_t DB_FindXAssetHeader_Internal = (DB_FindXAssetHeader_t)DB_FindXAssetHeader_Address;

	return DB_FindXAssetHeader_Internal(type, name.c_str());
}

void IW3::Cbuf_AddText(std::string command)
{
	command += "\n";
	auto string = command.c_str();

	__asm
	{
		mov eax, string
		mov ecx, 0
		call Cbuf_AddText_Address
	}
}

const std::map<IW3::SemanticName, codshared::TextureType> IW3::semanticToTextureType =
{
	{ SemanticName::TS_COLOR_MAP, codshared::TextureType::TT_COLOR },
	{ SemanticName::TS_NORMAL_MAP, codshared::TextureType::TT_NORMAL },
	{ SemanticName::TS_SPECULAR_MAP, codshared::TextureType::TT_SPECULAR },
	{ SemanticName::TS_WATER_MAP, codshared::TextureType::TT_WATER },
};
