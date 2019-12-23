#pragma once

#ifdef X86
struct IW3
{
public:
	// initilization, cleanup

	static uintptr_t CG_DObjGetWorldBoneMatrix_Address;
	static uintptr_t CG_DObjGetWorldTagMatrix_Address;
	static uintptr_t CG_DObjGetWorldTagMatrix_PosOffset_Address;

	static bool init(HMODULE game_hModule);
	static void cleanup();

	// 

	void CL_RunOncePerClientFrame();

	// main template requirements

	struct DObj;
	struct centity;
	struct XModel;

	enum EntityType
	{

	};

	uint32_t ENTITY_COUNT = 0;
	centity* cg_entities = nullptr;
	void* clientInfo = nullptr;

	static float getCameraFov();
	static Vector3 getCameraPosition();
	static Vector3 getCameraRotation();
	static DObj* Com_GetClientDObj(uint32_t entityID);
	static std::string SL_ConvertToString(uint16_t);
	static void CG_DObjGetWorldBoneMatrix(centity* entity, DObj* dobj, uint16_t boneIndex, Vector3& position, Matrix3x3& rotation);

	// game structs, functions

	struct DObjAnimMat;

	static DObjAnimMat* CG_DObjGetWorldBoneMatrix_Internal(centity* entity, DObj* dobj, uint16_t boneIndex);

	struct DObjAnimMat
	{
		float rot[4];
		float pos[3];
		float weight;
	};

	struct DObj
	{
		uint8_t padding[0x9];		// 0x0
		uint8_t modelCount;			// 0x9
		uint8_t padding2[0x3E];		// 0xA
		DObjAnimMat* animMats;		// 0x48
		uint8_t padding3[0x14];		// 0x4C
		XModel** models;			// 0x60
	};								// 0x64

	// map stuff

	enum XAssetType
	{
		XMODELPIECES,
		PHYSPRESET,
		XANIM,
		XMODEL,
		MATERIAL,
		TECHSET,
		IMAGE,
		SOUND,
		SNDCURVE,
		LOADED_SOUND,
		COL_MAP_SP,
		COL_MAP_MP,
		COM_MAP,
		GAME_MAP_SP,
		GAME_MAP_MP,
		MAP_ENTS,
		GFXWORLD,
		LIGHTDEF,
		UI_MAP,
		FONT,
		MENUFILE,
		MENU,
		LOCALIZE,
		WEAPON,
		SNDDRIVERGLOBALS,
		FX,
		IMPACTFX,
		AITYPE,
		MPTYPE,
		CHARACTER,
		XMODELALIAS,
		RAWFILE,
		STRINGTABLE,
	};

	struct DvarStringLimits
	{
		int32_t stringCount;
		const char** strings;
	};

	struct DvarIntegerLimits
	{
		int32_t min;
		int32_t max;
	};

	struct DvarFloatLimits
	{
		float min;
		float max;
	};

	union DvarLimits
	{
		DvarStringLimits enumeration;
		DvarIntegerLimits integer;
		DvarFloatLimits value;
		DvarFloatLimits vector;
	};

	struct DvarValueStringBuf
	{
		const char* pad;
		char string[12];
	};

	union DvarValue
	{
		bool enabled;
		int32_t integer;
		uint32_t unsignedInt;
		float value;
		float vector[4];
		const char* string;
		DvarValueStringBuf stringBuf;
		uint8_t color[4];
	};

	struct dvar_s
	{
		char* name;
		const char* description;
		uint16_t flags;
		uint8_t type;
		bool modified;
		DvarValue current;
		DvarValue latched;
		DvarValue reset;
		DvarLimits domain;
		dvar_s* next;
		dvar_s* hashNext;
	};

	enum MapType
	{
		MAPTYPE_NONE = 0x0,
		MAPTYPE_INVALID1 = 0x1,
		MAPTYPE_INVALID2 = 0x2,
		MAPTYPE_2D = 0x3,
		MAPTYPE_3D = 0x4,
		MAPTYPE_CUBE = 0x5,
		MAPTYPE_COUNT = 0x6,
	};

	enum SemanticName:uint8_t
	{
		TS_2D,
		TS_FUNCTION,
		TS_COLOR_MAP,
		TS_UNUSED_1,
		TS_UNUSED_2,
		TS_NORMAL_MAP,
		TS_UNUSED_3,
		TS_UNUSED_4,
		TS_SPECULAR_MAP,
		TS_UNUSED_5,
		TS_UNUSED_6,
		TS_WATER_MAP,
	};

	struct SunLightParseParams
	{
		float ambientScale;				// 0x0
		float ambientColor[3];			// 0x4
		float diffuseFraction;			// 0x10
		float sunLight;					// 0x14
		float sunColor[3];				// 0x18
		float diffuseColor[3];			// 0x24
		bool diffuseColorHasBeenSet;	// 0x30
		uint8_t padding_0x31[0x3];		// 0x31
		float angles[3];				// 0x34
		uint8_t padding_0x40[0x40];		// 0x40
	};									// 0x80

	union GfxTexture
	{
		LPDIRECT3DBASETEXTURE9 basemap;
		LPDIRECT3DTEXTURE9 map;
		LPDIRECT3DVOLUMETEXTURE9 volmap;
		LPDIRECT3DCUBETEXTURE9 cubemap;
	};

	struct GfxImage
	{
		MapType mapType;				// 0x0
		GfxTexture texture;				// 0x4
		uint8_t padding_0x8[0x10];		// 0x8
		uint16_t dimensions[3];			// 0x18
		uint8_t channelCount;			// 0x1E
		bool streaming;					// 0x1F
		const char* name;				// 0x20
	};									// 0x24

	typedef uint32_t PackedUnitVec;
	typedef uint32_t PackedTexCoords;

	struct GfxWorldVertex
	{
		float pos[3];					// 0x0
		float binormalSign;				// 0xC
		uint8_t color[4];				// 0x10
		float uv[2];					// 0x14
		uint8_t padding_0x1C[0x8];		// 0x1C
		PackedUnitVec normal;			// 0x24
		PackedUnitVec tangent;			// 0x28
	};									// 0x2C

	struct water_t
	{
		uint8_t padding[0x20];			// 0x0
		GfxImage* image;				// 0x20
	};									// 0x24

	struct MaterialWaterDef
	{
		uint8_t padding_0x0[0x40];		// 0x0
		water_t* map;					// 0x40
	};									// 0x44

	union MaterialTextureDefInfo
	{
		GfxImage* image;
		MaterialWaterDef* water;
	};

	struct MaterialTextureDef
	{
		uint8_t padding_0x0[0x7];		// 0x0
		SemanticName semantic;			// 0x7
		MaterialTextureDefInfo info;	// 0x8
	};									// 0xC

	struct Material
	{
		const char* name;				// 0x0
		uint8_t gameFlags;				// 0x4
		uint8_t sortKey;				// 0x5
		uint8_t padding_0x6[0xA];		// 0x6
		uint32_t surfaceTypeBits;		// 0x10
		uint8_t padding_0x14[0x26];		// 0x14
		uint8_t textureCount;			// 0x3A
		uint8_t padding_0x3B[0x9];		// 0x3B
		MaterialTextureDef* textures;	// 0x44
		uint8_t padding_0x48[0x8];		// 0x48
	};									// 0x50

	struct GfxSurface
	{
		uint8_t padding_0x0[0x4];		// 0x0
		uint32_t firstVertex;			// 0x4
		uint16_t vertexCount;			// 0x8
		uint16_t triCount;				// 0xA
		uint32_t baseIndex;				// 0xC
		Material* material;				// 0x10
		uint8_t padding_0x14[0x1C];		// 0x14
	};									// 0x30

	struct GfxPackedVertex
	{
		float pos[3];					// 0x0
		float binormalSign;				// 0xC
		uint8_t color[4];				// 0x10
		PackedTexCoords uv;				// 0x14
		PackedUnitVec normal;			// 0x18
		uint8_t padding[0x4];			// 0x1C
	};									// 0x20

	struct XSurface
	{
		uint8_t tileMode;				// 0x0
		bool deformed;					// 0x1
		uint16_t vertCount;				// 0x2
		uint16_t triCount;				// 0x4
		uint8_t padding_0x6[0x6];		// 0x6
		uint16_t* triIndices;			// 0xC
		uint16_t vertexWeightCounts[4];	// 0x10
		uint16_t* vertexWeigths;		// 0x18
		GfxPackedVertex* verts;			// 0x1C
		uint8_t padding_0x20[0x18];		// 0x20
	};									// 0x38

	struct XModelLodInfo
	{
		float distance;					// 0x0
		uint16_t surfaceCount;			// 0x4
		uint16_t firstSurface;			// 0x6
		uint8_t padding_0x8[0x14];		// 0x8
	};									// 0x1C

	struct XModel
	{
		const char* name;				// 0x0
		uint8_t boneCont;				// 0x4
		uint8_t rootBoneCount;			// 0x5
		uint8_t surfaceCount;			// 0x6
		uint8_t padding_0x7[0x1];		// 0x7
		uint16_t* boneNames;			// 0x8
		uint8_t* parentList;			// 0xC
		uint16_t* quaternions;			// 0x10
		float* transforms;				// 0x14
		uint8_t* partClassification;	// 0x18
		DObjAnimMat* baseMats;			// 0x1C
		XSurface* surfaces;				// 0x20
		Material** materials;			// 0x24
		XModelLodInfo lodInfo[4];		// 0x28
		uint8_t padding_0x80[0x44];		// 0x98
	};									// 0xDC

	struct GfxStaticModelDrawInst
	{
		uint8_t padding_0x0[0x4];		// 0x0
		float origin[3];				// 0x4
		float rotation[3][3];			// 0x10
		float scale;					// 0x34
		XModel* model;					// 0x38
		uint8_t padding_0x3C[0x10];		// 0x3C
	};									// 0x4C

	struct GfxWorld
	{
		const char* name;				// 0x0
		const char* baseName;			// 0x4
		uint8_t padding_0x8[0x8];		// 0x8
		uint32_t indexCount;			// 0x10
		uint16_t* indices;				// 0x14
		uint8_t padding_0x18[0x10];		// 0x18
		GfxImage* skyImage;				// 0x28
		uint8_t padding_0x2C[0x4];		// 0x2C
		uint32_t vertexCount;			// 0x30
		GfxWorldVertex* vertices;		// 0x34
		uint8_t padding_0x38[0x50];		// 0x38
		SunLightParseParams sunParams;	// 0x88
		uint8_t padding_0x108[0x13C];	// 0x108
		uint32_t modelCount;			// 0x244
		uint32_t surfaceCount;			// 0x248
		uint8_t padding_0x250[0x48];	// 0x24C
		GfxSurface* surfaces;			// 0x294
		uint8_t padding_0x298[0x4];		// 0x298
		GfxStaticModelDrawInst* models; // 0x29C
	};									// 0x300
};
#endif
