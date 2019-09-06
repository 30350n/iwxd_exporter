#pragma once

#ifndef X86
namespace H1
{
	extern void main();

	enum XAssetType
	{
		IMAGE = 0x10,
		GFXWORLD = 0x1F,
	};

	union DvarValue
	{
		int integer;
		bool boolean;
		const char* string;
		float number;
	};

	struct dvar_s
	{
		const char* name;			// 0x0
		std::uint64_t flags;		// 0x8
		DvarValue current;			// 0x10
	};								// 0x18

	enum MapType:uint8_t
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
		TS_UNUSED_7,
		TS_HEIGHT_MAP,
		TS_UNKNOWN_1,
		TS_ENVBRDFLUT_MAP,
		TS_OCCLUSION_MAP,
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
		ID3D11Texture2D* map;
	};

	struct GfxImage
	{
		GfxTexture texture;				// 0x0
		uint8_t padding_0x8[0x14];		// 0x8
		MapType mapType;				// 0x1C
		uint8_t padding_0x1D[0x23];		// 0x1D
		uint16_t dimensions[3];			// 0x40
		uint16_t channelCount;			// 0x46
		uint8_t padding_0x48[0x18];		// 0x48
		const char* name;				// 0x60
	};									// 0x68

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
	};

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
		uint32_t semanticHash;			// 0x0
		uint8_t padding_0x4[0x3];		// 0x4
		SemanticName semantic;			// 0x7
		MaterialTextureDefInfo info;	// 0x8
	};									// 0x10

	struct Material
	{
		const char* name;				// 0x0
		uint8_t gameFlags;				// 0x8
		uint8_t sortKey;				// 0x9
		uint8_t padding_0xA[0x16];		// 0xA
		uint32_t surfaceTypeBits;		// 0x20
		uint8_t padding_0x24[0xFC];		// 0x24
		uint8_t textureCount;			// 0x120
		uint8_t padding_0x121[0xF];		// 0x121
		MaterialTextureDef* textures;	// 0x130
		uint8_t padding_0x138[0x118];	// 0x138
	};									// 0x250

	struct GfxSurface
	{
		uint8_t padding_0x0[0x4];		// 0x0
		uint32_t firstVertex;			// 0x4
		uint8_t padding_0x8[0x8];		// 0x8
		uint16_t vertexCount;			// 0x10
		uint16_t triCount;				// 0x12
		uint32_t baseIndex;				// 0x14
		Material* material;				// 0x18
		uint8_t padding_0x20[0x8];		// 0x20
	};									// 0x28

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
		uint8_t padding_0x6[0x2];		// 0x6
		uint16_t vertexWeightCounts[8];	// 0x8
		GfxPackedVertex* verts;			// 0x18
		uint16_t* triIndices;			// 0x20
		uint8_t padding_0x28[0x30];		// 0x28
		uint16_t* vertexWeigths;		// 0x58
		uint8_t padding_0x60[0xA8];		// 0x60
	};									// 0x108

	struct XModelLod
	{
		float distance;					// 0x0
		uint16_t surfaceCount;			// 0x4
		uint16_t firstSurface;			// 0x6
		uint8_t padding_0x8[0x28];		// 0x8
		XSurface* surfaces;				// 0x30
		uint8_t padding_0x38[0x8];		// 0x38
	};									// 0x40

	struct XModel
	{
		const char* name;				// 0x0
		uint8_t boneCont;				// 0x8
		uint8_t rootBoneCount;			// 0x9
		uint8_t surfaceCount;			// 0xA
		uint8_t padding_0xB[0x2D];		// 0xB
		uint16_t* boneNames;			// 0x38
		uint8_t* parentList;			// 0x40
		uint16_t* quaternions;			// 0x48
		float* transforms;				// 0x50
		uint8_t* partClassification;	// 0x58
		uint8_t padding_0x60[18];		// 0x60
		Material** materials;			// 0x78
		XModelLod modelLods[6];			// 0x80
		uint8_t padding_0x80[0x44];		// 0x98
	};									// 0xDC

	struct GfxStaticModelDrawInst
	{
		float origin[3];				// 0x0
		float rotation[3][3];			// 0xC
		float scale;					// 0x30
		uint8_t padding_0x34[0x4];		// 0x34
		XModel* model;					// 0x38
		uint8_t padding_0x3C[0x10];		// 0x40
	};									// 0x50

	struct GfxWorld
	{
		const char* name;				// 0x0
		const char* baseName;			// 0x8
		uint8_t padding_0x10[0xC];		// 0x10
		uint32_t surfaceCount;			// 0x1C
		uint8_t padding_0x20[0x110];	// 0x20
		uint64_t vertexCount;			// 0x130
		GfxWorldVertex* vertices;		// 0x138
		uint8_t padding_0x140[0x30];	// 0x140
		uint64_t indexCount;			// 0x170
		uint16_t* indices;				// 0x178
		uint8_t padding_0x180[0x5C8];	// 0x180
		uint64_t modelCount;			// 0x748
		uint8_t padding_0x750[0x290];	// 0x750
		GfxSurface* surfaces;			// 0x9E0
		uint8_t padding_0x9E8[0x8];		// 0x9E8
		GfxStaticModelDrawInst* models; // 0x9F0
	};									// 0x9F8

	//GfxImage* skyImage;				// 0x640
	//SunLightParseParams sunParams;	// 0x88
};
#endif
