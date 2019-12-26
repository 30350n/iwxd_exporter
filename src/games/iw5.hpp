#pragma once

#ifdef UNDEFINED //X86
namespace IW5
{
	extern void main();

	struct XModelAngle
	{
		std::int16_t x;
		std::int16_t y;
		std::int16_t z;
		std::int16_t w;
	};

	struct XModelTagPos
	{
		float x;
		float y;
		float z;
	};

	struct DObjAnimMat
	{
		float quat[4];
		float trans[3];
		float transWeight;
	};

	struct Face
	{
		std::uint16_t v1;
		std::uint16_t v2;
		std::uint16_t v3;
	};

	struct XSurfaceVertexInfo
	{
		std::int16_t vertCount[4];
		std::uint16_t* vertsBlend;

		/*
		Count... Ok, here we go...

		(((vertCount[2] << 2) + vertCount[2]) +
		((vertCount[3] << 3) - vertCount[3]) +
		((vertCount[1] << 1) + vertCount[1])
		+ vertCount[0]) << 1*/
	};

	struct GfxPackedVertex
	{
		float xyz[3];
		float binormalSign;
		std::uint8_t color[4];
		std::uint32_t texCoord; // packed 
		std::uint32_t normal; // packed 
		std::uint32_t tangent; // packed 
	};

	struct XSurface
	{
		std::uint8_t pad1[2];
		std::uint16_t vertCount;
		std::uint16_t triCount;
		std::uint8_t streamHandle;
		std::uint8_t pad2[5];
		std::int32_t unknown;
		std::uint16_t* triIndices;
		XSurfaceVertexInfo vertexInfo;
		GfxPackedVertex* vertices;
		std::int32_t vertListCount;
		void* rigidVertLists;
		std::uint8_t pad5[24];
	};

	struct ModelSurface
	{
		char* name;
		XSurface* xSurface;
		std::int16_t xSurfacesCount; 		//	This is a copy of the count, the actual count is loaded from the parent XModelStreamInfo
		std::int16_t _pad;
		std::uint8_t unknown[0x18];			// partbits etc
	};

	struct XSurfaceLod
	{
		float dist;
		std::int16_t numSurfacesInLod;
		std::int16_t surfIndex;
		ModelSurface* surfaces;
		std::uint8_t pad3[32];
	};

	union GfxTexture
	{
		LPDIRECT3DBASETEXTURE9 basemap;
		LPDIRECT3DTEXTURE9 map;
		LPDIRECT3DVOLUMETEXTURE9 volmap;
		LPDIRECT3DCUBETEXTURE9 cubemap;
	};

	enum MapType : std::uint8_t
	{
		MAPTYPE_NONE = 0x0,
		MAPTYPE_INVALID1 = 0x1,
		MAPTYPE_INVALID2 = 0x2,
		MAPTYPE_2D = 0x3,
		MAPTYPE_3D = 0x4,
		MAPTYPE_CUBE = 0x5,
		MAPTYPE_COUNT = 0x6,
	};

	enum SemanticName : std::uint8_t
	{
		TS_2D,
		TS_FUNCTION,
		TS_COLOR_MAP,
		TS_DETAIL_MAP,
		TS_UNUSED_2,
		TS_NORMAL_MAP,
		TS_UNUSED_3,
		TS_UNUSED_4,
		TS_SPECULAR_MAP,
		TS_UNUSED_5,
		TS_UNUSED_6,
		TS_WATER_MAP,
	};

	struct GfxImage
	{
		GfxTexture texture; // 0x0
		MapType mapType; // 0x4
		std::uint8_t semantic; // 0x5
		std::uint8_t category; // 0x6
		std::uint8_t flags; // 0x7
		char padding[0x14]; // 0x8
		const char* name; // 0x1C
	}; // size unreliable

	struct water_t
	{
		uint8_t padding[0x20];			// 0x0
		GfxImage* image;				// 0x20
	};									// 0x24

	struct MaterialTextureDef
	{
		std::uint32_t nameHash;
		std::uint8_t nameStart;
		std::uint8_t nameEnd;
		std::uint8_t samplerState;
		SemanticName semantic;
		union
		{
			GfxImage* image;
			water_t * water;
		};
	};

	struct Material
	{
		const char* name;		// 0x0
		std::uint8_t gameFlags;	// 0x4
		std::uint8_t sortKey;	// 0x5
		std::uint8_t textureAtlasRowCount; // 0x6
		std::uint8_t textureAtlasColumnCount; // 0x7
		std::uint64_t drawSurf; // 0x8
		std::uint32_t surfaceTypeBits; // 0x10
		std::uint8_t padding[0x3A]; // 0x14
		std::uint8_t textureCount; // 0x4E
		std::uint8_t padding2[0x9]; // 0x4F
		MaterialTextureDef* textureTable; // 0x58
		std::uint8_t padding3[0x8]; // 0x5C
	};

	struct XModel
	{
		char* name; // 0x0
		std::uint8_t numBones; // 0x4
		std::uint8_t numRootBones;
		std::uint8_t numSurfaces;
		std::uint8_t lodRampType;
		float scale; // 0x8
		std::uint32_t noScalePartBits[6]; // 0xC
		short* boneNames; // 0x24
		std::uint8_t* parentList; // 0x28
		XModelAngle* tagAngles; // 0x2C
		XModelTagPos* tagPositions; // 0x30
		char* partClassification; // 0x34
		DObjAnimMat* animMatrix; // 0x38
		Material** materials; // 0x3C
		XSurfaceLod lods[4];
		std::uint8_t maxLoadedLod;
		std::uint8_t numLods;
		std::uint8_t collLod;
		std::uint8_t flags;
		void* colSurf;
		std::int32_t numColSurfs;
		std::int32_t contents;
		void* boneInfo;
		std::uint8_t pad5[36];
		void* physPreset;
		void* physCollmap;
		std::int32_t unk;
	}; // total size 308

	struct srfTriangles_t {

		std::uint32_t vertexLayerData;
		std::uint32_t firstVertex;
		std::uint16_t vertexCount;
		std::uint16_t triCount;
		std::uint32_t baseIndex;
	};


	struct GfxSurface {

		srfTriangles_t tris;
		Material* material;
		std::uint8_t lightmapIndex;
		std::uint8_t reflectionProbeIndex;
		std::uint8_t primaryLightIndex;
		std::uint8_t castsSunShadow;
	};

	struct GfxWorldVertex {

		float xyz[3];
		float binormalSign;
		std::uint8_t color[4];
		float texCoord[2];
		float lmapCoord[2];
		std::uint32_t normal; // packed unit vec
		std::uint32_t tangent; // packed unit vec
	};

	struct GfxPackedPlacement
	{
		float origin[3]; // 0x0
		float rotation[3][3]; // 0xC
		float scale; // 0x30
	}; // size 0x34

	struct GfxStaticModelDrawInst
	{
		GfxPackedPlacement placement; // 0x0
		XModel* model; // 0x34
		char padding_0x3C[0x14]; // 0x38
	}; // size 0x4C

	struct GfxWorld
	{
		const char* name; // "maps/mp/mp_x.d3dbsp"
		const char* baseName; // "mp_x"
		std::uint8_t padding[0x7C]; // 0x8
		std::uint32_t vertexCount; // 0x84
		GfxWorldVertex* vertices; // 0x88
		std::uint8_t padding2[0x10]; // 0x8C
		std::uint32_t indexCount; // 0x9C
		std::uint16_t* indices; // 0xA0
		std::uint8_t padding3[0x130]; // 0xA4
		std::uint32_t modelCount; // 0x1D4
		std::uint8_t padding4[0x14]; // 0x1D8
		std::uint32_t surfaceCount; // 0x1EC
		std::uint8_t padding5[0x38]; // 0x1F0
		GfxSurface* surfaces; // 0x228
		std::uint32_t padding6; // 0x22C
		GfxStaticModelDrawInst* models; // 0x230
		// ... 
	};

	const static auto MAX_DVARS = 4096;		// As specified in the engine

	enum class DvarType : std::int8_t
	{
		Boolean = 0,
		Float = 1,
		Float2 = 2,
		Float3 = 3,
		Float4 = 4,
		Integer = 5,
		Enum = 6,
		String = 7,
		Color = 8,
		RGB = 9 // Color without alpha
	};

	enum class DvarFlags : std::int32_t
	{
		None = 0,					// No flags
		Code = 1 << 0,				// Dvar is a code configuration variable and is saved in config_mp.cfg
		Reset = 1 << 1,				// Resets the variable on the next call to Dvar_Get(). Always sets the modified flag.
		CheatProtected = 1 << 2,	// Cannot be changed if cheats are disabled
		Duplicated = 1 << 3,		// Dvar has been duplicated
		Unk1 = 1 << 4,
		Unk2 = 1 << 5,				// Used by Dvar_SetVariant, has something to do with latched values
		Unk3 = 1 << 6,
		Unk4 = 1 << 7,
		// Created by a `set` command. Original dvar name pointer is not "owned"; a new name string is allocated.
		UserCreated = 1 << 8,
		UserInfo = 1 << 9,			// Sent to server on connect or change
		ServerInfo = 1 << 10,		// Sent in the ServerInfo response
		WriteProtected = 1 << 11,	// SetDvar will fail on attempting to set this dvar
		Unk5 = 1 << 12,
		ReadOnly = 1 << 13,			// Display only, cannot be set by user at all
		Unk6 = 1 << 14,
		AutoExec = 1 << 15,			// Dvar is set by an auto-execute script
		Printable = 1 << 16,
	};

	enum class DvarSetSource : std::int32_t
	{
		Internal,
		External,
		Script,
		DevGUI
	};

	union DvarValue
	{
		const char*		string;
		std::uint16_t	unsignedShort;
		std::int16_t	word;
		std::uint32_t	unsignedInteger;
		std::int32_t	integer;
		float			value;
		byte			boolean;
		float			vec2[2];
		float			vec3[3];
		float			vec4[4];
		std::uint8_t	color[4];

		DvarValue() { std::memset(this, 0, sizeof(*this)); }
		DvarValue(std::int32_t value) : integer(value) {};
		DvarValue(std::uint32_t value) : unsignedInteger(value) {};
		DvarValue(std::uint16_t value) : unsignedShort(value) {};
		DvarValue(std::int16_t value) : word(value) {};
		DvarValue(bool value) : boolean(value) {};
		DvarValue(float value) : value(value) {};
		DvarValue(std::uint8_t colors[]) { std::memcpy(color, colors, sizeof(color)); }
		DvarValue(const char* string) : string(string) {};
	};

	struct dvar_t
	{
		const char*		name;
		DvarFlags		flags;
		DvarType		type;
		bool			modified;
		std::uint8_t	_unk1[2];
		DvarValue		current;
		DvarValue		latched;
		DvarValue		defaultValue;
		std::uint64_t	domain;
		dvar_t*			next;
		dvar_t*			hashNext;

		dvar_t() { std::memset(this, 0, sizeof(*this)); }
	};
}

#endif;