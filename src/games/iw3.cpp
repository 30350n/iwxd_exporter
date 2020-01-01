#ifdef X86
#include "../stdafx.hpp"
#include "../memory.hpp"
#include "../coddemo.hpp"
#include "shared.hpp"
#include "iw3.hpp"

uintptr_t IW3::Dvar_FindVar_Address1;
uintptr_t IW3::Dvar_FindVar_Address2;
uintptr_t IW3::CG_DObjGetWorldBoneMatrix_Address;
uintptr_t IW3::CG_DObjGetWorldTagMatrix_Address;
uintptr_t IW3::CG_DObjGetWorldTagMatrix_PosOffset_Address;
uintptr_t IW3::demoName_Address;
uintptr_t IW3::SL_ConvertToString_Address;
uintptr_t IW3::clientDObjMap_Address;
uintptr_t IW3::dobjBuf_Address;
uintptr_t IW3::refdef_Address;
uintptr_t IW3::CL_RunOncePerClientFrame_Address;
uintptr_t IW3::CG_CalcFov_Address;

std::filesystem::path IW3::directory = "IW3D/recordings";
std::filesystem::path IW3::textureDirectory = directory / "textures";
std::string IW3::extension_demo = "iw3d";
std::string IW3::extension_map = "iw3m";

bool IW3::isWritingFrame = false;

std::ofstream IW3::output;

uint8_t IW3::frameBufferPosition = 0;
std::array<coddemo::Frame, 16> IW3::frameBuffer;

util::table<std::string> IW3::xmodelNameTable;
util::table<coddemo::Material> IW3::materialTable;
util::table<std::string> IW3::stringTable;

IW3::centity* IW3::cg_entities = nullptr;
IW3::clientinfo_t* IW3::clientInfo = nullptr;

void mov_edi(void* var);

bool IW3::init(HMODULE game_hModule)
{
	std::map<uintptr_t*, memory::pattern_t> patternMap =
	{
		{ &Dvar_FindVar_Address1, { 0x56B5D0, "56 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? A1 ?? ?? ?? ?? 85 C0 74 19 8B 35 ?? ?? ?? ?? EB 03 8D 49 00 6A 00 FF D6 8B 0D ?? ?? ?? ?? 85 C9 75 F2 8B C7", 0 } },
		//{ &Dvar_FindVar_Address2, { 0x0, "56 57 68 ?? ?? ?? ?? FF 15 ?? ?? ?? ?? A1 ?? ?? ?? ?? 85 C0 74 18", 0 } },
		{ &CG_DObjGetWorldBoneMatrix_Address, { 0x4352E0, "83 EC 14 53 8B 1D ?? ?? ?? ?? 55", 0 } },
		{ &CG_DObjGetWorldTagMatrix_Address, { 0x434070, "83 EC 34 53 8B 5C 24 40 55 8B 6C 24 48", 0 } },
		{ &demoName_Address, { 0x468AE2, "68 ?? ?? ?? ?? 89 2D ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 44 24 58", 1 } },
		{ &SL_ConvertToString_Address, { 0x47DAFC, "8B 15 ?? ?? ?? ?? 8D 0C 40 84 5C 8A 02", 2 } },
		{ &clientDObjMap_Address, { 0x4024C2, "0F B7 04 45 ?? ?? ?? ?? 66 85 C0 74 0E 0F BF F8 6B FF 64", 4 } },
		{ &dobjBuf_Address, { 0x4024D3, "81 C7 ?? ?? ?? ?? 75 05", 2 } },
		{ &refdef_Address, { 0x452A84, "BE ?? ?? ?? ?? D9 1C 24 E8 ?? ?? ?? ?? 8D 44 24 18", 1 } },
		{ &CL_RunOncePerClientFrame_Address, { 0x46C8D0, "56 B9 ?? ?? ?? ?? 8B F0", 0 } },
		{ &CG_CalcFov_Address, { 0x450510, "55 8B EC 83 E4 F8 83 EC 08 D9 45 08 DC 0D", 0 } },
	};	

	memory::findPatterns(game_hModule, patternMap);

	MessageBox(0, "", "", 1);

	if (Dvar_FindVar_Address1 != -1)
	{
		IW3::Dvar_FindVar = [&](std::string name)
		{
			typedef IW3::dvar_t* (__cdecl* Dvar_FindVar_t)();
			Dvar_FindVar_t Dvar_FindVar_Internal = (Dvar_FindVar_t)IW3::Dvar_FindVar_Address1;

			mov_edi((void*)name.c_str());
			return Dvar_FindVar_Internal();
		};

		Dvar_FindVar_Address2 = 0;
	}
	else if (Dvar_FindVar_Address2 != -1)
	{
		IW3::Dvar_FindVar = [&](std::string name)
		{
			typedef IW3::dvar_t* (__cdecl* Dvar_FindVar_t)(const char* name);
			Dvar_FindVar_t Dvar_FindVar_Internal = (Dvar_FindVar_t)IW3::Dvar_FindVar_Address2;

			return Dvar_FindVar_Internal(name.c_str());
		};

		Dvar_FindVar_Address1 = 0;
	}

	for (auto pattern : patternMap)
	{
		printf("0x%X\n", *pattern.first);

		if (*pattern.first == -1)
		{
			return false;
		}
	}

	CG_DObjGetWorldTagMatrix_PosOffset_Address = CG_DObjGetWorldTagMatrix_Address + 0x15C;

	CL_RunOncePerClientFrame_detour = memory::detourFunction((void*)CL_RunOncePerClientFrame_Address, 6, hkCL_RunOncePerClientFrame);
	CG_CalcFov_detour = memory::detourFunction((void*)CG_CalcFov_Address, 6, hkCG_CalcFov);

	std::filesystem::create_directories(textureDirectory);

	return true;
}

void IW3::cleanup()
{
	memory::restoreFunction((void*)CL_RunOncePerClientFrame_Address, 6, CL_RunOncePerClientFrame_detour);
	memory::restoreFunction((void*)CG_CalcFov_Address, 6, CG_CalcFov_detour);
}

bool IW3::record_start()
{
	return coddemo::record_start<IW3>(directory);
}

void IW3::record_stop()
{
	coddemo::record_stop<IW3>();
}

void* IW3::CL_RunOncePerClientFrame_detour = 0;
__declspec(naked) void IW3::hkCL_RunOncePerClientFrame()
{
	__asm pushad

	coddemo::record_frame<IW3>();

	__asm popad
	__asm mov eax, coddemo::frameTime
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
	return ((refdef_t*)refdef_Address)->position;
}

Vector3 IW3::getCameraRotation()
{
	return util::cameraMatrixToEuler(((refdef_t*)refdef_Address)->viewmatrix);
}

IW3::DObj* IW3::Com_GetClientDObj(uint32_t entityID)
{
	uint16_t dobjID = ((uint16_t*)clientDObjMap_Address)[entityID];
	return &((DObj*)dobjBuf_Address)[dobjID];
}

std::string IW3::SL_ConvertToString(uint16_t index)
{
	if (index)
	{
		return (char*)((*(uintptr_t*)SL_ConvertToString_Address) + 0xC * index + 0x4);
	}

	return "";
}

//typedef void* (__cdecl* DB_FindXAssetHeader_t)(XAssetType type, const char* name);
//DB_FindXAssetHeader_t DB_FindXAssetHeader = (DB_FindXAssetHeader_t)0x489570;

std::function<IW3::dvar_t * (std::string name)> IW3::Dvar_FindVar;

__declspec(naked) void mov_edi(void* var)
{
	__asm mov edi, var
}

IW3::DObjAnimMat* IW3::CG_DObjGetWorldBoneMatrix_Internal(centity* entity, DObj* dobj, uint16_t boneIndex)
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

void IW3::CG_DObjGetWorldBoneMatrix(centity* entity, DObj* dobj, uint16_t boneIndex, Vector3& position, Matrix3x3& rotation)
{
	DObjAnimMat* animMat = CG_DObjGetWorldBoneMatrix_Internal(entity, dobj, boneIndex);
	Vector3 offset = Vector3(*(float**)CG_DObjGetWorldTagMatrix_PosOffset_Address);

	position = Vector3(animMat->pos) + offset;
	rotation = Matrix3x3::fromQuaternion(animMat->rot);
}

/*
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

void main()
{
	std::string mapname = Dvar_FindVar("mapname")->current.string;

	if (mapname == "")
	{
		printf("ERROR: No map found!\nPlease load a map before loading the map exporter.\n\nPress any key to exit...");
		getchar();
		return;
	}

	GfxWorld* gameWorld = (GfxWorld*)DB_FindXAssetHeader(XAssetType::GFXWORLD, util::va("maps/mp/%s.d3dbsp", mapname.c_str()).c_str());

#ifdef DEBUG
	printf("GfxWorld: %p\n", (void*)gameWorld);
	getchar();

	void* xmodel = DB_FindXAssetHeader(XAssetType::XMODEL, "body_mp_arab_regular_engineer");
	printf("XModel: %p\n", xmodel);
	getchar();

	void* colMap = DB_FindXAssetHeader(XAssetType::COL_MAP_MP, util::va("maps/mp/%s.d3dbsp", mapname.c_str()).c_str());
	printf("ColMap: %p\n", colMap);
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
	// name + sky

	outWorld->game = Codmap::GameID::IW3;
	outWorld->name = gfxWorld->baseName;

	outWorld->sky.sunIntensity = gfxWorld->sunParams.sunLight;
	memcpy(outWorld->sky.sunRotation, gfxWorld->sunParams.angles, sizeof(float) * 3);
	memcpy(outWorld->sky.sunColor, gfxWorld->sunParams.sunColor, sizeof(float) * 3);

	outWorld->sky.skyTexture.d3dTexture.d3d9cubemap = gfxWorld->skyImage->texture.cubemap;
	outWorld->sky.skyTexture.name = gfxWorld->skyImage->name;
	outWorld->sky.skyTexture.textureType = (Codmap::TextureType)gfxWorld->skyImage->mapType;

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
			material.textures[j].textureType = semanticToTextureType.find(materials[i]->textures[j].semantic)->second;

			switch (materials[i]->textures[j].semantic)
			{
				case SemanticName::TS_COLOR_MAP:
				case SemanticName::TS_NORMAL_MAP:
				case SemanticName::TS_SPECULAR_MAP:
					material.textures[j].name = materials[i]->textures[j].info.image->name;
					material.textures[j].d3dTexture.d3d9basemap = materials[i]->textures[j].info.image->texture.basemap;
					material.textures[j].mapType = mapTypeToMapType.find(materials[i]->textures[j].info.image->mapType)->second;
					break;

				case SemanticName::TS_WATER_MAP:
					printf("channels: %u, dimensions: %u %u %u, type: %u",
						materials[i]->textures[j].info.water->map->image->channelCount,
						materials[i]->textures[j].info.water->map->image->dimensions[0],
						materials[i]->textures[j].info.water->map->image->dimensions[1],
						materials[i]->textures[j].info.water->map->image->dimensions[2],
						materials[i]->textures[j].info.water->map->image->mapType);

					material.textures[j].name = materials[i]->textures[j].info.water->map->image->name;
					material.textures[j].d3dTexture.d3d9basemap = materials[i]->textures[j].info.water->map->image->texture.basemap;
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
	std::sort(xmodels.begin(), xmodels.end(), util::pointerCompare);

	outWorld->xmodels.resize(xmodels.size());
	for (uint32_t i = 0; i < (uint32_t)xmodels.size(); i++)
	{
		outWorld->xmodels[i].name = xmodels[i]->name;

		// surfaces

		outWorld->xmodels[i].surfaces.resize(xmodels[i]->lodInfo[HIGHEST_LOD].surfaceCount);
		for (uint16_t j = 0; j < xmodels[i]->lodInfo[HIGHEST_LOD].surfaceCount; j++)
		{
			// vertices

			uint16_t surfaceIndex = xmodels[i]->lodInfo[HIGHEST_LOD].firstSurface + j;
			XSurface* inputSurface = &xmodels[i]->surfaces[surfaceIndex];

			outWorld->xmodels[i].surfaces[surfaceIndex].vertices.resize(inputSurface->vertCount);
			for (uint16_t k = 0; k < inputSurface->vertCount; k++)
			{
				Codmap::Vertex vertex;

				memcpy(vertex.pos, inputSurface->verts[k].pos, sizeof(float) * 3);
				shared::unpackPackedUnitVec_A(vertex.normal, inputSurface->verts[k].normal);
				shared::unpackPackedTexCoords(vertex.uvs[0].pos, inputSurface->verts[k].uv);
				memcpy(vertex.colors[0], inputSurface->verts[k].color, sizeof(uint8_t) * 4);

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

				memcpy(instance.pos, gfxWorld->models[j].origin, sizeof(float) * 3);
				util::matrixToEuler(gfxWorld->models[j].rotation, instance.rot);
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
			shared::unpackPackedUnitVec_A(vertex.normal, gfxWorld->vertices[index].normal);
			vertex.uvs[0].pos[0] = gfxWorld->vertices[index].uv[0];
			vertex.uvs[0].pos[1] = 1.0f - gfxWorld->vertices[index].uv[1];
			vertex.colors[0][0] = gfxWorld->vertices[index].color[3];
			vertex.colors[0][1] = gfxWorld->vertices[index].color[3];
			vertex.colors[0][2] = gfxWorld->vertices[index].color[3];
			vertex.colors[0][3] = gfxWorld->vertices[index].color[3];

			outWorld->surfaces[i].vertices[j] = vertex;
		}

		// faces

		outWorld->surfaces[i].faces.resize(gfxWorld->surfaces[i].triCount);
		for (uint16_t j = 0; j < gfxWorld->surfaces[i].triCount; j++)
		{
			Codmap::Face face;

			uint32_t index = gfxWorld->surfaces[i].baseIndex + j * 3;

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
*/

#endif
