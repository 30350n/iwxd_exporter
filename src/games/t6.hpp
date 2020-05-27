#pragma once

#include "shared.hpp"

struct T6
{
	static bool init(HMODULE game_hModule);
	static void cleanup();

	static const codshared::GameID GAME_ID = codshared::GameID::T6;
	static const uint32_t ENTITY_COUNT = 4096;
	static const uint32_t HIGHEST_LOD = 0;

	inline static const std::filesystem::path DIRECTORY = "T6D";
	inline static const std::string EXTENSION_DEMO = "t6d";
	inline static const std::string EXTENSION_MAP = "t6m";

	struct DObj;
	struct DObjAnimMat;
	struct centity;
	struct WeaponDef;
	struct refdef_t;
	struct clientinfo_t;
	struct cg_t;
	struct dvar_t;
	struct XModel;
	struct GfxImage;
	struct GfxWorldVertex;
	struct GfxSurface;
	struct GfxWorld;

	enum EntityType:int32_t;
	enum XAssetType:int32_t;
	enum SemanticName:uint8_t;

	static uintptr_t Dvar_FindVar_Address;
	static uintptr_t CG_DObjGetWorldBoneMatrix_Address;
	static uintptr_t DB_FindXAssetHeader_Address;
	static uintptr_t CL_RunOncePerClientFrame_Address;
	static uintptr_t CG_CalcFov_Address;
	static uintptr_t SL_ConvertToString_Address;
	static uintptr_t Cbuf_AddText_Address;
	static uintptr_t Com_GetClientDObj_Address;

	static void** DB_XAssetPool;
	static GfxImage* g_GfxImagePool;

	static void* CL_RunOncePerClientFrame_detour;
	static void hkCL_RunOncePerClientFrame();
	static void* CG_CalcFov_detour;
	static void hkCG_CalcFov(float fov);

	// main template requirements

	static const std::map<SemanticName, codshared::TextureType> semanticToTextureType;

	static float getCameraFov();
	static Vector3 getCameraPosition();
	static Vector3 getCameraRotation();
	static std::string getDemoName();
	static void pauseDemo();
	static void resumeDemo();
	static GfxWorldVertex* getVertex(GfxWorld* world, GfxSurface* surface, uint16_t index);
	static Vector3 unpackPackedUnitVec(const uint32_t packed);
	static shared::ipak_handler assetHandler;
	static void loadImageAssets();

	static DObj* Com_GetClientDObj(uint32_t entityID);
	static std::string SL_ConvertToString(uint16_t);
	static dvar_t* Dvar_FindVar(std::string name);
	static DObjAnimMat* CG_DObjGetWorldBoneMatrix_Internal(centity* entity, DObj* dobj, uint32_t boneIndex);
	static Matrix4x4 CG_DObjGetWorldBoneMatrix(centity* entity, DObj* dobj, uint32_t boneIndex);
	static void* DB_FindXAssetHeader(XAssetType type, std::string name);
	static void Cbuf_AddText(std::string command);

	// game structs

	/*struct tagInfo_t
	{
		gentity_t* parent; // (req)
		gentity_t* next;
		unsigned __int16 name;
		bool blendToParent;
		bool blendOnlyYaw;
		bool collisionPhysics;
		int index;
		vec3_t axis[4];
		vec3_t parentInvAxis[4];
	};

	struct gentity_t
	{
		struct __declspec(align(2)) entityState_s
		{
			int number;
			LerpEntityState lerp;
			int time2;
			unsigned int loopSoundId;
			int solid;
			renderOptions_s renderOptions;
			$72CF1A1A1998C3D3856B7CBEA1FE5B75 un2;
			$8A55D3BB0C758A956A56F8E75035F352 un3;
			unsigned int partBits[5];
			clientLinkInfo_t clientLinkInfo;
			int clientMask[1];
			char events[4];
			unsigned int eventParms[4];
			unsigned int eventParm;
			__int16 eType; // (req)
			__int16 groundEntityNum;
			$32A75A724673AB33BA2D603F67D50EA7 index;
			__int16 otherEntityNum;
			__int16 attackerEntityNum;
			__int16 enemyModel;
			Weapon weapon; // (req)
			Weapon lastStandPrevWeapon;
			unsigned __int16 targetname;
			__int16 loopSoundFade;
			__int16 eventSequence;
			char surfType;
			char clientNum;
			char iHeadIcon;
			char weaponModel;
			$5941A7488DBCD59DA5C855EBC8EBAB48 un1;
		};
		struct entityShared_t
		{
			char linked;
			char bmodel;
			char svFlags;
			char inuse; // (req)
			int broadcastTime;
			vec3_t mins;
			vec3_t maxs;
			int contents;
			vec3_t absmin;
			vec3_t absmax;
			vec3_t currentOrigin; // (req)
			vec3_t currentAngles; // (req)
			EntHandle ownerNum;
			int eventTime;
		};
		gclient_t* client;
		actor_t* actor;
		sentient_t* sentient;
		TurretInfo* pTurretInfo;
		Destructible* destructible;
		vehicle_t* vehicle;
		unsigned __int16 model;
		char physicsObject;
		char takedamage;
		char active;
		char nopickup;
		char handler;
		char team;
		char avoidHandle;
		unsigned __int16 classname;
		unsigned __int16 target;
		unsigned __int16 targetname;
		unsigned __int16 script_noteworthy;
		unsigned int attachIgnoreCollision;
		int spawnflags;
		int flags;
		int eventTime;
		int freeAfterEvent;
		int unlinkAfterEvent;
		int clipmask;
		int processedFrame;
		EntHandle parent; 
		int nextthink;
		int health;
		int maxHealth;
		int damage;
		flame_timed_damage_t flame_timed_damage[4];
		int last_timed_radius_damage;
		int count;
		$084D4AACCC54A8BAA8CA622D09C50977 ___u36;
		EntHandle missileTargetEnt;
		$8B2B5A2D6EB549120AB558355B552286 snd_wait;
		tagInfo_t* tagInfo; // (req)
		gentity_t* tagChildren;
		unsigned __int16 attachModelNames[19];
		unsigned __int16 attachTagNames[19];
		XAnimTree_s* pAnimTree;
		unsigned __int16 disconnectedLinks;
		int iDisconnectTime;
		int useCount;
		int physObjId;
		gentity_t* nextFree;
		int birthTime;
		int ikPlayerclipTerrainTime;
		int ikDisableTerrainMappingTime;
	};*/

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

	struct DvarInteger64Limits
	{
		int64_t min;                                    // 0x0
		int64_t max;                                    // 0x8
	};                                                  // 0x10

	struct DvarFloatLimits
	{
		float min;                                      // 0x0
		float max;                                      // 0x4
	};                                                  // 0x8

	union DvarLimits
	{
		DvarStringLimits enumeration;
		DvarIntegerLimits integer;
		DvarInteger64Limits integer64;
		DvarFloatLimits value;
		DvarFloatLimits vector;
	};                                                  // 0x10

	union DvarValue
	{
		bool enabled;
		int32_t integer;
		uint32_t unsignedInteger;
		int64_t integer64;
		uint64_t unsignedInteger64;
		float value;
		float vector[4];
		const char* string;
		uint8_t color[4];
	};                                                  // 0x10

	enum dvarType_t
	{
		DVAR_TYPE_INVALID,
		DVAR_TYPE_BOOL,
		DVAR_TYPE_FLOAT,
		DVAR_TYPE_FLOAT_2,
		DVAR_TYPE_FLOAT_3,
		DVAR_TYPE_FLOAT_4,
		DVAR_TYPE_INT,
		DVAR_TYPE_ENUM,
		DVAR_TYPE_STRING,
		DVAR_TYPE_COLOR,
		DVAR_TYPE_INT64,
		DVAR_TYPE_LINEAR_COLOR_RGB,
		DVAR_TYPE_COLOR_XYZ,
		DVAR_TYPE_COUNT,
	};

	struct dvar_t
	{
		const char* name;                               // 0x0
		const char* description;                        // 0x4
		int32_t hash;                                   // 0x8
		uint32_t flags;                                 // 0xC
		dvarType_t type;                                // 0x10
		int32_t modified;                               // 0x14
		DvarValue current;                              // 0x18
		DvarValue latched;                              // 0x28
		DvarValue reset;                                // 0x38
		DvarLimits domain;                              // 0x48
		dvar_t* hashNext;                               // 0x58
	};                                                  // 0x5C

	struct DObjAnimMat
	{
		float rot[4];                                   // 0x0
		float pos[3];                                   // 0x10
		float weight;                                   // 0x1C
	};                                                  // 0x20

	// map structs

	enum XAssetType
	{
		XMODELPIECES,
		PHYSPRESET,
		PHYSCONSTRAINTS,
		DESTRUCTIBLEDEF,
		XANIMPARTS,
		XMODEL,
		MATERIAL,
		TECHNIQUE_SET,
		IMAGE,
		SOUND,
		SOUND_PATCH,
		CLIPMAP,
		CLIPMAP_PVS,
		COMWORLD,
		GAMEWORLD_SP,
		GAMEWORLD_MP,
		MAP_ENTS,
		GFXWORLD,
		LIGHT_DEF,
		UI_MAP,
		FONT,
		FONTICON,
		MENULIST,
		MENU,
		LOCALIZE_ENTRY,
		WEAPON,
		WEAPONDEF,
		WEAPON_VARIANT,
		WEAPON_FULL,
		ATTACHMENT,
		ATTACHMENT_UNIQUE,
		WEAPON_CAMO,
		SNDDRIVER_GLOBALS,
		FX,
		IMPACT_FX,
		AITYPE,
		MPTYPE,
		MPBODY,
		MPHEAD,
		CHARACTER,
		XMODELALIAS,
		RAWFILE,
		STRINGTABLE,
		LEADERBOARD,
		XGLOBALS,
		DDL,
		GLASSES,
		EMBLEMSET,
		SCRIPTPARSETREE,
		KEYVALUEPAIRS,
		VEHICLEDEF,
		MEMORYBLOCK,
		ADDON_MAP_ENTS,
		TRACER,
		SKINNEDVERTS,
		QDB,
		SLUG,
		FOOTSTEP_TABLE,
		FOOTSTEPFX_TABLE,
		ZBARRIER,
		STRING,
		ASSETLIST,
		REPORT,
		DEPEND,
		FULL_COUNT,
	};

	enum MapType:uint8_t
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
		TS_OCCLUSION_MAP,
		TS_WATER_MAP,
	};

	struct SunLightParseParams
	{
		char name[64];
		uint32_t control;
		float sunRotation[3];                           //
		float ambientColor[4];
		float sunCd[4];
		float sunCs[4];
		float skyColor[4];
		float exposure;
		float fogTransitionTime;
		
		float baseDist;
		float halfDist;
		float baseHeight;
		float halfHeight;
		float sunFogPitch;
		float sunFogYaw;
		float sunFogInner;
		float sunFogOuter;
		float fogColor[3];
		float fogOpacity;
		float sunFogColor[3];
		float sunFogOpacity;
	};                                                  // 0xD8

	union GfxTexture
	{
		void* d3d11map;
	};

	struct GfxImage
	{
		GfxTexture texture;                             // 0x0
		MapType mapType;                                // 0x4
		uint8_t unknown_0x5[0xD];                       // 0x5
		uint16_t channelCount;                          // 0x12
		uint16_t dimensions[3];                         // 0x14
		uint8_t unknown_0x1A[0x2E];                     // 0x1A
		const char* name;                               // 0x48
		uint32_t hash;                                  // 0x4C
	};                                                  // 0x50

	typedef uint32_t PackedUnitVec;
	typedef uint32_t PackedTexCoords;

	struct GfxWorldVertex
	{
		float pos[3];                                   // 0x0
		float binormalSign;                             // 0xC
		uint8_t color[4];                               // 0x10
		PackedTexCoords uv;                             // 0x14
		PackedUnitVec normal;                           // 0x18
		PackedUnitVec tangent;                          // 0x1C
		uint8_t unknown_0x1C[0x4];                      // 0x20
	};                                                  // 0x24

	union MaterialTextureDefInfo
	{
		GfxImage* image;
	};                                                  // 0x4

	struct MaterialTextureDef
	{
		uint8_t unknown_0x0[0x7];                       // 0x0
		SemanticName semantic;                          // 0x7
		uint8_t unknown_0x8[0x4];                       // 0x8
		MaterialTextureDefInfo info;                    // 0xC
	};

	struct Material
	{
		const char* name;                               // 0x0
		uint8_t unknown_0x4[0x5];                       // 0x4
		uint8_t sortKey;                                // 0x9
		uint8_t unknown_0x6[0xA];                       // 0xA
		uint32_t surfaceTypeBits;                       // 0x14
		uint8_t unknown_0x18[0x3C];                     // 0x18
		uint8_t textureCount;                           // 0x54
		uint8_t unknown_[0x9];                          // 0x55
		MaterialTextureDef* textures;                   // 0x60
		uint8_t unknown_0x64[0x8];                      // 0x64
	};                                                  // 0x6C

	struct GfxSurface
	{
		uint8_t unknown_0x0[0xC];                       // 0x0
		uint32_t vertexOffset;                          // 0xC
		uint8_t unknown_0x10[0x18];                     // 0x10
		uint16_t vertexCount;                           // 0x28
		uint16_t triangleCount;                         // 0x2A
		uint32_t baseIndex;                             // 0x2C
		Material* material;                             // 0x30
		uint8_t unknown_0x14[0x1C];                     // 0x34
	};                                                  // 0x50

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
		uint8_t vertListCount;                          // 0x1
		uint16_t flags;                                 // 0x2
		uint16_t vertexCount;                           // 0x4
		uint16_t triangleCount;                         // 0x6
		uint8_t unknown_0x8[0x4];                       // 0x8
		uint16_t* indices;                              // 0xC
		uint16_t weightCounts[4];                       // 0x10
		uint16_t* vertexWeights;                        // 0x18
		float* tensionData;                             // 0x1C
		GfxPackedVertex* vertices;                      // 0x20
		void* vertexBuffer;                             // 0x24
		XRigidVertList* vertList;                       // 0x28
		uint8_t unknown_0x2C[0x24];                     // 0x2C
	};                                                  // 0x50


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
		uint8_t unknown_0x98[0x60];                     // 0x98
	};                                                  // 0xF8

	struct GfxStaticModelDrawInst
	{
		uint8_t unknown_0x0[0x4];                       // 0x0
		float origin[3];                                // 0x4
		float rotation[3][3];                           // 0x10
		float scale;                                    // 0x34
		XModel* xmodel;                                 // 0x38
		uint8_t unknown_0x3C[0x5C];                     // 0x3C
	};                                                  // 0x98

	struct GfxWorld
	{
		const char* name;                               // 0x0
		const char* baseName;                           // 0x4
		uint8_t unknown_0x8[0x20];                      // 0x8
		SunLightParseParams sunParams;                  // 0x28 (req)
		uint8_t unknown_0x100[0xA8];                    // 0x100
		uint32_t vertexCount;                           // 0x1A8
		uint32_t vertexDataSize;                        // 0x1AC
		GfxWorldVertex* vertices;                       // 0x1B0
		void* vertexBuffer;                             // 0x1B4
		uint32_t vertexDataSize2;                       // 0x1B8
		GfxWorldVertex* vertices2;                      // 0x1BC
		void* vertexBuffer2;                            // 0x1C0
		uint32_t indexCount;                            // 0x1C4
		uint16_t* indices;                              // 0x1C8 (req)
		uint8_t unknown_0x1CC[0x118];                   // 0x1CC
		GfxImage* skyImage;                             // 0x2E4 (req)
		uint8_t unknown_0x2E8[0x28];                    // 0x2E8
		uint32_t modelCount;                            // 0x310 (req)
		uint32_t surfaceCount;                          // 0x314 (req)
		uint8_t unknown_0x318[0x50];                    // 0x318
		GfxSurface* surfaces;                           // 0x368 (req)
		GfxStaticModelDrawInst* models;                 // 0x36C (req)
		uint8_t unknown_0x370[0x94];                    // 0x370
	};                                                  // 0x404
};

