#include <stdafx.hpp>
#include <util/memory.hpp>
#include <exporter/coddemo.hpp>
#include "t6.hpp"

uintptr_t T6::Dvar_FindVar_Address;

bool T6::init(HMODULE game_hModule)
{
	Dvar_FindVar_Address = memory::findPattern(game_hModule, { 0x56B5D0, "8B 44 24 04 85 C0 74 ?? 80 38 00 74 ?? E9", 0, false, true });

	dvar_t* test = Dvar_FindVar("mapname");
	printf("test %p\n", test);
	getchar();
	//std::string mapName = codshared::getMapName<T6>();
	//printf("mapname: %s\n", mapName.c_str());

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

void T6::pauseDemo()
{

}

void T6::resumeDemo()
{

}

Vector3 T6::unpackPackedUnitVec(const uint32_t packed)
{
	return shared::unpackPackedUnitVec_B(packed);
}

T6::dvar_t* T6::Dvar_FindVar(std::string name)
{
	typedef dvar_t* (__cdecl* Dvar_FindVar_t)(const char*);
	Dvar_FindVar_t Dvar_FindVar_Internal = (Dvar_FindVar_t)Dvar_FindVar_Address;

	return Dvar_FindVar_Internal(name.c_str());
}