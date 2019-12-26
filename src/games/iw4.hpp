#pragma once

#ifdef UNDEFINED //X86
namespace IW4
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

	struct XSurfaceCTEntry
	{
		char pad[24];
		int numNode;
		char* node; // el size 16
		int numLeaf;
		short* leaf;
	};

	struct XSurfaceCT
	{
		int pad;
		int pad2;
		XSurfaceCTEntry* entry;
	};

	struct XSurface
	{
		std::uint16_t pad_0x0; // 0x0
		std::uint16_t vertCount; // 0x2
		std::uint16_t triCount; // 0x4
		std::uint8_t pad_0x6[0x6]; // 0x6
		std::uint16_t* triIndices; // 0xC
		std::uint8_t pad_0x10[0xC]; // 0x10
		GfxPackedVertex* vertices; // 0x1C
		std::int32_t vertListCount; // 0x20
		void* rigidVertLists; // 0x24
		std::uint8_t pad5[24]; // 0x28
	};

	struct XModelSurfs
	{
		char* name;
		XSurface* surfaces;
		int numSurfaces;
		char pad[24];
	};

	struct XSurfaceLod
	{
		float dist;
		short numSurfacesInLod;
		short surfIndex;
		XModelSurfs* surfaces;
		char pad3[32];
	};

	union GfxTexture
	{
		//LPDIRECT3DBASETEXTURE9 basemap;
		//LPDIRECT3DTEXTURE9 map;
		//LPDIRECT3DVOLUMETEXTURE9 volmap;
		//LPDIRECT3DCUBETEXTURE9 cubemap;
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
		uint8_t padding[0x40];			// 0x0
		GfxImage* image;				// 0x40
		// ...
	};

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
		std::uint8_t padding[0x34]; // 0x14
		std::uint8_t textureCount; // 0x48
		std::uint8_t padding2[0xB]; // 0x49
		MaterialTextureDef* textureTable; // 0x54
		std::uint8_t padding3[0x8]; // 0x58
	};

	struct XModel
	{
		char* name;			//4
		char numBones;				//5
		char numSubBones;			//6
		char numSurfaces;			//7
		char lodRampType;			//8
		//char pad3[28];				//36
		float scale;
		unsigned int noScalePartBits[6];
		short* boneNames;
		unsigned char* parentList;
		XModelAngle* tagAngles;
		XModelTagPos* tagPositions;
		char* partClassification;
		char* animMatrix;
		Material** materials;
		XSurfaceLod lods[4];
		char maxLoadedLod;
		char numLods;
		char collLod;
		char flags;
		void* colSurf;
		int numColSurfs;
		int contents;
		void* boneInfo;
		void* physPreset;
		void* physCollmap;
	}; // total size 304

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
		std::uint8_t padding[0x70]; // 0x8
		std::uint32_t vertexCount; // 0x78
		GfxWorldVertex* vertices; // 0x7C
		std::uint8_t padding2[0x10]; // 0x80
		std::uint32_t indexCount; // 0x90
		std::uint16_t* indices; // 0x94
		std::uint8_t padding3[0x130]; // 0x98
		std::uint32_t modelCount; // 0x1C8
		std::uint8_t padding4[0x14]; // 0x1CC
		std::uint32_t surfaceCount; // 0x1E0
		std::uint8_t padding5[0x38]; // 0x1E4
		GfxSurface* surfaces; // 0x21C
		std::uint32_t padding6; // 0x220
		GfxStaticModelDrawInst* models; // 0x224
		// ... 
	};



	typedef enum
	{
		DVAR_FLAG_NONE = 0x0,			//no flags
		DVAR_FLAG_SAVED = 0x1,			//saves in config_mp.cfg for clients
		DVAR_FLAG_LATCHED = 0x2,			//no changing apart from initial value (although it might apply on a map reload, I think)
		DVAR_FLAG_CHEAT = 0x4,			//cheat
		DVAR_FLAG_REPLICATED = 0x8,			//on change, this is sent to all clients (if you are host)
		DVAR_FLAG_UNKNOWN10 = 0x10,			//unknown
		DVAR_FLAG_UNKNOWN20 = 0x20,			//unknown
		DVAR_FLAG_UNKNOWN40 = 0x40,			//unknown
		DVAR_FLAG_UNKNOWN80 = 0x80,			//unknown
		DVAR_FLAG_USERCREATED = 0x100,		//a 'set' type command created it
		DVAR_FLAG_USERINFO = 0x200,		//userinfo?
		DVAR_FLAG_SERVERINFO = 0x400,		//in the getstatus oob
		DVAR_FLAG_WRITEPROTECTED = 0x800,		//write protected
		DVAR_FLAG_UNKNOWN1000 = 0x1000,		//unknown
		DVAR_FLAG_READONLY = 0x2000,		//read only (same as 0x800?)
		DVAR_FLAG_UNKNOWN4000 = 0x4000,		//unknown
		DVAR_FLAG_UNKNOWN8000 = 0x8000,		//unknown
		DVAR_FLAG_UNKNOWN10000 = 0x10000,		//unknown
		DVAR_FLAG_DEDISAVED = 0x1000000,		//unknown
		DVAR_FLAG_NONEXISTENT = 0xFFFFFFFF	//no such dvar
	} dvar_flag;

	typedef enum
	{
		DVAR_TYPE_BOOL = 0,
		DVAR_TYPE_FLOAT = 1,
		DVAR_TYPE_FLOAT_2 = 2,
		DVAR_TYPE_FLOAT_3 = 3,
		DVAR_TYPE_FLOAT_4 = 4,
		DVAR_TYPE_INT = 5,
		DVAR_TYPE_ENUM = 6,
		DVAR_TYPE_STRING = 7,
		DVAR_TYPE_COLOR = 8,
		//DVAR_TYPE_INT64	= 9 only in Tx
	} dvar_type;
	// 67/72 bytes figured out
	union dvar_value_t
	{
		char*	string;
		int		integer;
		float	value;
		bool	boolean;
		float	vec2[2];
		float	vec3[3];
		float	vec4[4];
		BYTE	color[4];
	};
	union dvar_maxmin_t
	{
		int i;
		float f;
	};
	typedef struct dvar_t
	{
		//startbyte:endbyte
		const char*		name; //0:3
		const char*		description; //4:7
		unsigned int	flags; //8:11
		char			type; //12:12
		char			pad2[3]; //13:15
		dvar_value_t	current; //16:31
		dvar_value_t	latched; //32:47
		dvar_value_t	defaultValue; //48:64
		dvar_maxmin_t min; //65:67
		dvar_maxmin_t max; //68:72 woooo
	} dvar_t;
}
#endif;