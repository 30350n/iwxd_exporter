#pragma once

#include "shared.hpp"

struct IW3
{
	static bool init(HMODULE game_hModule);
	static void cleanup();

	static const codshared::GameID GAME_ID = codshared::GameID::IW3;
	static const uint32_t ENTITY_COUNT = 4096;
	static const uint32_t HIGHEST_LOD = 0;

	inline static const std::filesystem::path DIRECTORY = "IW3D";
	inline static const std::string EXTENSION_DEMO = "iw3d";
	inline static const std::string EXTENSION_MAP = "iw3m";

	struct DObj;
	struct DObjAnimMat;
	struct centity;
	struct WeaponDef;
	struct refdef_t;
	struct clientinfo_t;
	struct cg_t;
	struct dvar_t;
	struct XModel;
	struct GfxWorldVertex;
	struct GfxSurface;
	struct GfxWorld;

	enum EntityType :int32_t;
	enum XAssetType :int32_t;
	enum SemanticName :uint8_t;

	static uintptr_t Dvar_FindVar_Address1;
	static uintptr_t Dvar_FindVar_Address2;
	static uintptr_t CG_DObjGetWorldBoneMatrix_Address;
	static uintptr_t CG_DObjGetWorldTagMatrix_PosOffset_Address;
	static uintptr_t DB_FindXAssetHeader_Address;
	static uintptr_t CL_RunOncePerClientFrame_Address;
	static uintptr_t CG_CalcFov_Address;
	static uintptr_t SL_ConvertToString_Address;
	static uintptr_t Cbuf_AddText_Address;
	static uintptr_t DemoPause_Address;
	static uintptr_t CG_DrawConnectionInterrupted_Address;

	static uint16_t* clientDObjMap;
	static DObj* dobjBuf;
	static centity* cg_entities;
	static DObj** cg_weapons;
	static WeaponDef** weaponDefs;
	static refdef_t* refdef;
	static clientinfo_t* clientInfo;
	static cg_t* cg;
	static char* demoName;

	static void* CL_RunOncePerClientFrame_detour;
	static void hkCL_RunOncePerClientFrame();
	static void* CG_CalcFov_detour;
	static void hkCG_CalcFov(float fov);

	// main template requirements

	static const std::map<SemanticName, codshared::TextureType> semanticToTextureType;

	static float cameraFov;
	static float getCameraFov();
	static Vector3 getCameraPosition();
	static Vector3 getCameraRotation();
	static std::string getDemoName();
	static void pauseDemo();
	static void resumeDemo();
	static GfxWorldVertex* getVertex(GfxWorld* world, GfxSurface* surface, uint16_t index);
	static Vector3 unpackPackedUnitVec(const uint32_t packed);
	static shared::iwd_handler assetHandler;
	static void loadImageAssets() {}

	static DObj* Com_GetClientDObj(uint32_t entityID);
	static std::string SL_ConvertToString(uint16_t);
	static std::function<dvar_t* (std::string name)> Dvar_FindVar;
	static dvar_t* Dvar_FindVar1(std::string name);
	static dvar_t* Dvar_FindVar2(std::string name);
	static DObjAnimMat* CG_DObjGetWorldBoneMatrix_Internal(centity* entity, DObj* dobj, uint32_t boneIndex);
	static Matrix4x4 CG_DObjGetWorldBoneMatrix(centity* entity, DObj* dobj, uint32_t boneIndex);
	static void* DB_FindXAssetHeader(XAssetType type, std::string name);
	static void Cbuf_AddText(std::string command);

	// game structs
	
	struct CEntPlayerInfo
	{
		DObjAnimMat* animMat;                           // 0x0
		// ...
	};

	enum EntityType
	{
		ENTTYPE_INVALID = 0,
		ENTTYPE_PLAYER = 1,
		ENTTYPE_CORPSE = 2,
		ENTTYPE_WEAPON = 3,
		ENTTYPE_PROJECTILE = 4,
		ENTTYPE_PROP = 6,
	};

	struct centity
	{
		uint8_t unknown_0x0[0x2];                       // 0x0
		bool currentValid;                              // 0x2 (req)
		uint8_t unknown_0x3[0xD];                       // 0x3
		void* killcamRagdollHandle;                     // 0x10
		void* ragdollHandle;                            // 0x14
		uint8_t	unknown_0x18[0x4];                      // 0x18
		float lerpOrigin[3];                            // 0x1C (req)
		float lerpAngles[3];                            // 0x28 (req)
		uint8_t	unknown_0x34[0xC];                      // 0x34
		CEntPlayerInfo* playerInfo;                     // 0x40
		uint8_t	unknown_0x44[0x30];                     // 0x44
		float newOrigin[3];                             // 0x74
		uint8_t	unknown_0x80[0x4C];                     // 0x80
		uint32_t clientNum;                             // 0xCC
		EntityType type;                                // 0xD0 (req)
		DWORD eFlags;                                   // 0xD4
		uint8_t	unknown_0xD8[0xC];                      // 0xD8
		float oldOrigin[3];                             // 0xE4
		uint8_t	unknown_0xF0[0x68];                     // 0xF0
		uint32_t parentEntity;                          // 0x158 (req)
		uint8_t	unknown_0x15C[0x34];                    // 0x15C
		uint32_t weapon;                                // 0x190 (req)
		uint32_t weaponModel;                           // 0x194
		uint8_t	unknown_0x198[0x28];                    // 0x198
		bool isAlive;                                   // 0x1C0
		uint8_t	unknown_0x1C4[0x1B];                    // 0x1C1
	};                                                  // 0x1DC

	struct WeaponDef
	{
		char* internalName;                             // 0x0
		char* displayName;                              // 0x4
		uint8_t unknown_0x8[0x4];                       // 0x8
		XModel* gunXModel[16];                          // 0xC
		XModel* handXModel;                             // 0x4C
		char* xAnimNames[33];                           // 0x50
		char* modeName;                                 // 0xD4
		uint8_t unknown_0xD8[0x1E4];                    // 0xD8
		XModel* worldModel[16];                         // 0x2BC
		XModel* worldClipModel;                         // 0x2FC
		XModel* rocketModel;                            // 0x300
		XModel* knifeModel;                             // 0x304
		XModel* worldKnifeModel;                        // 0x308
	};                                                  // 0x30C

	struct clientinfo_t
	{
		uint32_t infoValid;                             // 0x0
		void* nextValid;                                // 0x4
		uint32_t clientNum;                             // 0x8
		char name[0x30];                                // 0xC
		char body[0x40];                                // 0x3C
		char head[0x40];                                // 0x7C
		char attachModelNames[6][0x40];                 // 0xBC
		char attachTagNames[6][0x40];                   // 0x23C
		uint8_t unknown[0x110];                         // 0x3BC
	};                                                  // 0x4CC

	struct cg_t
	{
		uint32_t clientNum;                             // 0x0
		uint32_t localClientNum;                        // 0x4
		// ...
	};

	struct refdef_t
	{
		int32_t windowPosition[2];                      // 0x0
		uint32_t windowSize[2];                         // 0x8
		float tanHalfFovX;                              // 0x10
		float tanHalfFovY;                              // 0x14
		float position[3];                              // 0x18
		float viewmatrix[3][3];                         // 0x1C
		// ...
	};

	struct DObjAnimMat
	{
		float rot[4];                                   // 0x0
		float pos[3];                                   // 0x10
		float weight;                                   // 0x1C
	};                                                  // 0x20

	struct DObj
	{
		void* animTree;                                 // 0x0
		uint16_t duplicateParts;                        // 0x4
		uint16_t entnum;                                // 0x6
		uint8_t duplicatePartsSize;                     // 0x8
		uint8_t modelCount;                             // 0x9
		uint8_t boneCount;                              // 0xA
		uint8_t unknown_0xB[0x3D];                      // 0xB
		DObjAnimMat* animMats;                          // 0x48
		float radius;                                   // 0x4C
		int hidePartBits[4];                            // 0x50
		XModel** models;                                // 0x60
	};                                                  // 0x64

	// map structs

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
		int32_t stringCount;                            // 0x0
		const char** strings;                           // 0x4
	};                                                  // 0x8

	struct DvarIntegerLimits
	{
		int32_t min;                                    // 0x0
		int32_t max;                                    // 0x4
	};                                                  // 0x8

	struct DvarFloatLimits
	{
		float min;                                      // 0x0
		float max;                                      // 0x4
	};                                                  // 0x8

	union DvarLimits
	{
		DvarStringLimits enumeration;
		DvarIntegerLimits integer;
		DvarFloatLimits value;
		DvarFloatLimits vector;
	};                                                  // 0x8

	struct DvarValueStringBuf
	{
		const char* unknown;                            // 0x0
		char string[0xC];                               // 0x4
	};                                                  // 0x10

	union DvarValue
	{
		bool enabled;
		int32_t integer;
		uint32_t unsignedInteger;
		float value;
		float vector[4];
		const char* string;
		DvarValueStringBuf stringBuf;
		uint8_t color[4];
	};                                                  // 0x10

	struct dvar_t
	{
		const char* name;                               // 0x0
		const char* description;                        // 0x4
		uint16_t flags;                                 // 0x8
		uint8_t type;                                   // 0xA
		bool modified;                                  // 0xB
		DvarValue current;                              // 0xC
		DvarValue latched;                              // 0x1C
		DvarValue reset;                                // 0x2C
		DvarLimits domain;                              // 0x3C
		dvar_t* next;                                   // 0x44
		dvar_t* hashNext;                               // 0x48
	};                                                  // 0x4C

	enum MapType
	{
		MAPTYPE_NONE,
		MAPTYPE_INVALID1,
		MAPTYPE_INVALID2,
		MAPTYPE_2D,
		MAPTYPE_3D,
		MAPTYPE_CUBE,
		MAPTYPE_COUNT,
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
		float ambientScale;                             // 0x0
		float ambientColor[3];                          // 0x4
		float diffuseFraction;                          // 0x10
		float sunIntensity;                             // 0x14
		float sunColor[3];                              // 0x18
		float diffuseColor[3];                          // 0x24
		bool diffuseColorHasBeenSet;                    // 0x30
		uint8_t unknown_0x31[0x3];                      // 0x31
		float sunRotation[3];                           // 0x34
		uint8_t unknown_0x40[0x40];                     // 0x40
	};                                                  // 0x80

	union GfxTexture
	{
		void* d3d9Map;
	};

	struct GfxImage
	{
		MapType mapType;                                // 0x0
		GfxTexture texture;                             // 0x4
		uint8_t unknown_0x8[0x10];                      // 0x8
		uint16_t dimensions[3];                         // 0x18
		uint8_t channelCount;                           // 0x1E
		bool streaming;                                 // 0x1F
		const char* name;                               // 0x20
	};                                                  // 0x24

	typedef uint32_t PackedUnitVec;
	typedef uint32_t PackedTexCoords;

	struct GfxWorldVertex
	{
		float pos[3];                                   // 0x0
		float binormalSign;                             // 0xC
		uint8_t color[4];                               // 0x10
		float uv[2];                                    // 0x14
		uint8_t unknown_0x1C[0x8];                      // 0x1C
		PackedUnitVec normal;                           // 0x24
		PackedUnitVec tangent;                          // 0x28
	};                                                  // 0x2C

	struct water_t
	{
		uint8_t unknown_0x0[0x20];                      // 0x0
		GfxImage* image;                                // 0x20
	};                                                  // 0x24

	struct MaterialWaterDef
	{
		uint8_t unknown_0x0[0x40];                      // 0x0
		water_t* map;                                   // 0x40
	};                                                  // 0x44

	union MaterialTextureDefInfo		
	{
		GfxImage* image;
		MaterialWaterDef* water;
	};                                                  // 0x4

	struct MaterialTextureDef
	{
		uint8_t unknown_0x0[0x7];                       // 0x0
		SemanticName semantic;                          // 0x7
		MaterialTextureDefInfo info;                    // 0x8
	};                                                  // 0xC

	struct Material
	{
		const char* name;                               // 0x0
		uint8_t shitFlags;                              // 0x4
		uint8_t sortKey;                                // 0x5
		uint8_t unknown_0x6[0xA];                       // 0x6
		uint32_t surfaceTypeBits;                       // 0x10
		uint8_t unknown_0x14[0x26];                     // 0x14
		uint8_t textureCount;                           // 0x3A
		uint8_t unknown_0x3B[0x9];                      // 0x3B
		MaterialTextureDef* textures;                   // 0x44
		uint8_t unknown_0x48[0x8];                      // 0x48
	};                                                  // 0x50

	struct GfxSurface
	{
		uint8_t unknown_0x0[0x4];                       // 0x0
		uint32_t firstVertex;                           // 0x4
		uint16_t vertexCount;                           // 0x8
		uint16_t triangleCount;                         // 0xA
		uint32_t baseIndex;                             // 0xC
		Material* material;                             // 0x10
		uint8_t unknown_0x14[0x1C];                     // 0x14
	};                                                  // 0x30

	struct GfxPackedVertex
	{
		float pos[3];                                   // 0x0
		float binormalSign;                             // 0xC
		uint8_t color[4];                               // 0x10
		PackedTexCoords uv;                             // 0x14
		PackedUnitVec normal;                           // 0x18
		uint8_t unknown_0x1C[0x4];                      // 0x1C
	};                                                  // 0x20

	struct XRigidVertList
	{
		uint16_t boneOffset;                            // 0x0
		uint16_t vertexCount;                           // 0x2
		uint16_t triangleOffset;                        // 0x4
		uint16_t triangleCount;                         // 0x6
		void* collisionTree;                            // 0x8
	};                                                  // 0xC

	struct XSurface
	{
		uint8_t tileMode;                               // 0x0
		bool deformed;                                  // 0x1
		uint16_t vertexCount;                           // 0x2
		uint16_t triangleCount;                         // 0x4
		uint8_t unknown_0x6[0x6];                       // 0x6
		uint16_t* indices;                              // 0xC
		uint16_t weightCounts[4];                       // 0x10
		uint16_t* vertexWeights;                        // 0x18
		GfxPackedVertex* vertices;                      // 0x1C
		uint32_t vertListCount;                         // 0x20
		XRigidVertList* vertList;                       // 0x24
		uint8_t unknown_0x28[0x10];                     // 0x28
	};                                                  // 0x38

	struct XModelLodInfo
	{
		float distance;                                 // 0x0
		uint16_t surfaceCount;                          // 0x4
		uint16_t firstSurface;                          // 0x6
		uint8_t unknown_0x8[0x14];                      // 0x8
	};                                                  // 0x1C

	struct XModel
	{
		const char* name;                               // 0x0
		uint8_t boneCount;                              // 0x4
		uint8_t rootBoneCount;                          // 0x5
		uint8_t surfaceCount;                           // 0x6
		uint8_t unknown_0x7[0x1];                       // 0x7
		uint16_t* boneNames;                            // 0x8
		uint8_t* parentList;                            // 0xC
		uint16_t* quaternions;                          // 0x10
		float* transforms;                              // 0x14
		uint8_t* partClassification;                    // 0x18
		DObjAnimMat* baseMats;                          // 0x1C
		XSurface* surfaces;                             // 0x20
		Material** materials;                           // 0x24
		XModelLodInfo lodInfo[4];                       // 0x28
		uint8_t unknown_0x80[0x44];                     // 0x98
	};                                                  // 0xDC

	struct GfxStaticModelDrawInst
	{
		uint8_t unknown_0x0[0x4];                       // 0x0
		float origin[3];                                // 0x4
		float rotation[3][3];                           // 0x10
		float scale;                                    // 0x34
		XModel* xmodel;                                 // 0x38
		uint8_t unknown_0x3C[0x10];                     // 0x3C
	};                                                  // 0x4C

	struct GfxWorld
	{
		const char* name;                               // 0x0
		const char* baseName;                           // 0x4
		uint8_t unknown_0x8[0x8];                       // 0x8
		uint32_t indexCount;                            // 0x10
		uint16_t* indices;                              // 0x14
		uint8_t unknown_0x18[0x10];                     // 0x18
		GfxImage* skyImage;                             // 0x28
		uint8_t unknown_0x2C[0x4];                      // 0x2C
		uint32_t vertexCount;                           // 0x30
		GfxWorldVertex* vertices;                       // 0x34
		uint8_t unknown_0x38[0x50];                     // 0x38
		SunLightParseParams sunParams;                  // 0x88
		uint8_t unknown_0x108[0x13C];                   // 0x108
		uint32_t modelCount;                            // 0x244
		uint32_t surfaceCount;                          // 0x248
		uint8_t unknown_0x250[0x48];                    // 0x24C
		GfxSurface* surfaces;                           // 0x294
		uint8_t unknown_0x298[0x4];                     // 0x298
		GfxStaticModelDrawInst* models;                 // 0x29C
	};                                                  // 0x300
};
