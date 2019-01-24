#pragma once

#ifdef X86
namespace T6
{
	extern void main();

	enum XAssetType
	{
		XMODELPIECES = 0x0,
		PHYSPRESET = 0x1,
		PHYSCONSTRAINTS = 0x2,
		DESTRUCTIBLEDEF = 0x3,
		XANIMPARTS = 0x4,
		XMODEL = 0x5,
		MATERIAL = 0x6,
		TECHNIQUE_SET = 0x7,
		IMAGE = 0x8,
		SOUND = 0x9,
		SOUND_PATCH = 0xA,
		CLIPMAP = 0xB,
		CLIPMAP_PVS = 0xC,
		COMWORLD = 0xD,
		GAMEWORLD_SP = 0xE,
		GAMEWORLD_MP = 0xF,
		MAP_ENTS = 0x10,
		GFXWORLD = 0x11,
		LIGHT_DEF = 0x12,
		UI_MAP = 0x13,
		FONT = 0x14,
		FONTICON = 0x15,
		MENULIST = 0x16,
		MENU = 0x17,
		LOCALIZE_ENTRY = 0x18,
		WEAPON = 0x19,
		WEAPONDEF = 0x1A,
		WEAPON_VARIANT = 0x1B,
		WEAPON_FULL = 0x1C,
		ATTACHMENT = 0x1D,
		ATTACHMENT_UNIQUE = 0x1E,
		WEAPON_CAMO = 0x1F,
		SNDDRIVER_GLOBALS = 0x20,
		FX = 0x21,
		IMPACT_FX = 0x22,
		AITYPE = 0x23,
		MPTYPE = 0x24,
		MPBODY = 0x25,
		MPHEAD = 0x26,
		CHARACTER = 0x27,
		XMODELALIAS = 0x28,
		RAWFILE = 0x29,
		STRINGTABLE = 0x2A,
		LEADERBOARD = 0x2B,
		XGLOBALS = 0x2C,
		DDL = 0x2D,
		GLASSES = 0x2E,
		EMBLEMSET = 0x2F,
		SCRIPTPARSETREE = 0x30,
		KEYVALUEPAIRS = 0x31,
		VEHICLEDEF = 0x32,
		MEMORYBLOCK = 0x33,
		ADDON_MAP_ENTS = 0x34,
		TRACER = 0x35,
		SKINNEDVERTS = 0x36,
		QDB = 0x37,
		SLUG = 0x38,
		FOOTSTEP_TABLE = 0x39,
		FOOTSTEPFX_TABLE = 0x3A,
		ZBARRIER = 0x3B,
		COUNT = 0x3C,
		STRING = 0x3C,
		ASSETLIST = 0x3D,
		REPORT = 0x3E,
		DEPEND = 0x3F,
		FULL_COUNT = 0x40,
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

	struct DvarInteger64Limits
	{
		int64_t min;
		int64_t max;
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
		DvarInteger64Limits integer64;
		DvarFloatLimits value;
		DvarFloatLimits vector;
	};

	union DvarValue
	{
		bool enabled;
		int32_t integer;
		uint32_t unsignedInt;
		int64_t integer64;
		uint64_t unsignedInt64;
		float value;
		float vector[4];
		const char* string;
		uint8_t color[4];
	};

	enum dvarType_t
	{
		DVAR_TYPE_INVALID = 0x0,
		DVAR_TYPE_BOOL = 0x1,
		DVAR_TYPE_FLOAT = 0x2,
		DVAR_TYPE_FLOAT_2 = 0x3,
		DVAR_TYPE_FLOAT_3 = 0x4,
		DVAR_TYPE_FLOAT_4 = 0x5,
		DVAR_TYPE_INT = 0x6,
		DVAR_TYPE_ENUM = 0x7,
		DVAR_TYPE_STRING = 0x8,
		DVAR_TYPE_COLOR = 0x9,
		DVAR_TYPE_INT64 = 0xA,
		DVAR_TYPE_LINEAR_COLOR_RGB = 0xB,
		DVAR_TYPE_COLOR_XYZ = 0xC,
		DVAR_TYPE_COUNT = 0xD,
	};

	struct __declspec(align(8)) dvar_s
	{
		const char* name;
		const char* description;
		int hash;
		unsigned int flags;
		dvarType_t type;
		bool modified;
		DvarValue current;
		DvarValue latched;
		DvarValue reset;
		DvarLimits domain;
		dvar_s *hashNext;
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

	struct GfxWorldSun
	{
		uint32_t control;
		float angles[3];
		float ambientColor[4];
		float sunCd[4];
		float sunCs[4];
		float skyColor[4];
		float exposure;
	};

	struct SunLightParseParams
	{
		char name[64];						// 0x0
		GfxWorldSun* initWorldSun;			// 0x40
		float fogTransitionTime;			// 0x44
		void* initWorldFog;					// 0x48
	};										// 0x4C

	union GfxTexture
	{
		LPDIRECT3DBASETEXTURE9 basemap;
		LPDIRECT3DTEXTURE9 map;
		LPDIRECT3DVOLUMETEXTURE9 volmap;
		LPDIRECT3DCUBETEXTURE9 cubemap;
	};

	struct GfxImage
	{
		GfxTexture basemap;
		char unknown2;
		char unknown3;
		char unknown4;
		char unknown5;
		int size;
		uint16_t dimensions[3];
		uint8_t channelCount;
		bool streaming;
		unsigned int baseSize;
		char *pixels;
		char unknownData2[0x80];
		const char *name;
		unsigned int hash;
	};

	typedef uint32_t PackedUnitVec;
	typedef uint32_t PackedTexCoords;

	struct GfxWorldVertex
	{
		float pos[3];						// 0x0
		float binormalSign;					// 0xC
		uint8_t color[4];					// 0x10
		PackedTexCoords uv;					// 0x14
		PackedUnitVec normal;				// 0x18
		PackedUnitVec tangent;				// 0x1C
		uint8_t padding_0x24[0x4];			// 0x20
	};										// 0x24

	struct MaterialTextureDef
	{
		uint8_t padding_0x0[0x7];			// 0x0
		SemanticName semantic;				// 0x7
		uint8_t padding_0x8[0x4];			// 0x8
		GfxImage* image;					// 0xC
	};										// 0x10

	struct Material
	{
		const char* name;					// 0x0
		uint32_t gameFlags;					// 0x4
		uint8_t padding_0x5[0x1];			// 0x8
		uint8_t sortKey;					// 0x9
		uint8_t padding_0x10[0x52];			// 0xA
		uint32_t surfaceTypeBits;			// 0x5C
		uint32_t layeredSurfaceTypes;		// 0x60
		uint8_t padding_0x64[0x4];			// 0x64
		uint32_t surfaceFlags;				// 0x68
		uint8_t padding_0x6C[0x4];			// 0x6C
		// align 8
		uint8_t padding_0x70[0x24];			// 0x70
		uint8_t textureCount;				// 0x94
		uint8_t padding_0x95[0x9];			// 0x95
		MaterialTextureDef* textures;		// 0x9E
		uint8_t padding_0xA2[0xC];			// 0xA2
	};										// 0xAE

	struct GfxSurface
	{
		uint8_t padding_0x0[0xC];			// 0x0
		uint32_t vertexDataOffset0;			// 0xC
		uint8_t padding_0x10[0xC];			// 0x10
		uint32_t vertexDataOffset1;			// 0x1C
		uint32_t firstVertex;				// 0x20
		uint8_t padding_0x24[0x4];			// 0x24
		uint16_t vertexCount;				// 0x28
		uint16_t triCount;					// 0x2A
		uint32_t baseIndex;					// 0x2C
		Material* material;					// 0x30
		uint8_t padding_0x34[0x24];			// 0x34
	};										// 0x58

	struct GfxPackedVertex
	{
		float pos[3];						// 0x0
		float binormalSign;					// 0xC
		uint8_t color[4];					// 0x10
		PackedTexCoords uv;					// 0x14
		PackedUnitVec normal;				// 0x18
		uint8_t padding[0x4];				// 0x1C
	};										// 0x20

	struct __declspec(align(16)) XSurface
	{
		uint8_t tileMode;					// 0x0
		uint8_t vertListCount;				// 0x1
		uint16_t flags;						// 0x2
		uint16_t vertCount;					// 0x4
		uint16_t triCount;					// 0x6
		uint16_t firstVertex;				// 0x8
		uint16_t* triIndices;				// 0x1C
		uint16_t vertexWeightCounts[4];		// 0x20
		uint16_t* vertexWeigths;			// 0x28
		uint8_t* padding_0x2C[0x4];			// 0x2C
		GfxPackedVertex* verts;				// 0x30
		uint8_t* padding_0x34[0x24];		// 0x34
	};										// 0x54 (0x60)

	struct XModelLodInfo
	{
		float distance;						// 0x0
		uint16_t surfaceCount;				// 0x4
		uint16_t firstSurface;				// 0x6
		uint8_t padding_0x8[0x14];			// 0x8
	};										// 0x1C

	struct XModel
	{
		const char* name;					// 0x0
		uint8_t boneCont;					// 0x4
		uint8_t rootBoneCount;				// 0x5
		uint8_t surfaceCount;				// 0x6
		uint8_t padding_0x7[0x1];			// 0x7
		uint16_t* boneNames;				// 0x8
		uint8_t* parentList;				// 0xC
		uint16_t* quaternions;				// 0x10
		float* transforms;					// 0x14
		uint8_t* partClassification;		// 0x18
		uint8_t padding_0x1C[4];			// 0x1C
		XSurface* surfaces;					// 0x20
		Material** materials;				// 0x24
		XModelLodInfo lodInfo[4];			// 0x28
		uint8_t padding_0x80[0x44];			// 0x98
	};										// 0xDC

	struct GfxStaticModelDrawInst
	{
		uint8_t padding_0x0[0x4];			// 0x0
		float origin[3];					// 0x4
		float rotation[3][3];				// 0x10
		float scale;						// 0x34
		XModel* model;						// 0x38
		uint8_t padding_0x3C[0x50];			// 0x88
	};

	struct GfxWorld
	{
		const char *name;					// 0x0
		const char *baseName;				// 0x4
		uint8_t padding_0x8[0x20];			// 0x8
		SunLightParseParams sunParams;		// 0x28 ?
		uint8_t padding_0x74[0xA8];			// 0x74
		uint32_t vertexCount;				// 0x1A8
		uint32_t vertexDataSize0;			// 0x1AC x
		GfxWorldVertex* vertices0;			// 0x1B0 x
		void* vertexBuffer0;				// 0x1B4 x
		uint32_t vertexDataSize1;			// 0x1B8 x
		GfxWorldVertex* vertices1;			// 0x1BC x
		void* vertexBuffer1;				// 0x1C0 x
		uint32_t indexCount;				// 0x1C4 x
		uint16_t* indices;					// 0x1C8 x
		uint8_t padding_0x140[0xE8];		// 0x1CC
		GfxImage* outdoorImage;				// 0x2B4 ?
		uint8_t padding_0x22C[0x24];		// 0x2B8
		unsigned int smodelCount;			// 0x310 x
		unsigned int staticSurfaceCount;	// 0x314 x
		/*unsigned int litSurfsBegin;
		unsigned int litSurfsEnd;
		unsigned int litTransSurfsBegin;
		unsigned int litTransSurfsEnd;
		unsigned int emissiveSurfsBegin;
		unsigned int emissiveSurfsEnd;
		unsigned int emissiveOpaqueSurfsBegin;
		unsigned int emissiveOpaqueSurfsEnd;
		unsigned int emissiveTransSurfsBegin;
		unsigned int emissiveTransSurfsEnd;
		unsigned int smodelVisDataCount;
		unsigned int surfaceVisDataCount;*/
		uint8_t padding_0x258[0x64];		// 0x2E4
		GfxSurface *surfaces;				// 0x348
		GfxStaticModelDrawInst *smodels;	// 0x34C
	};
};
#endif
