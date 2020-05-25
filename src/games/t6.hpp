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

	enum EntityType :int32_t;
	enum XAssetType :int32_t;
	enum SemanticName :uint8_t;

	static uintptr_t Dvar_FindVar_Address;

	static void* CL_RunOncePerClientFrame_detour;
	static void hkCL_RunOncePerClientFrame();
	static void* CG_CalcFov_detour;
	static void hkCG_CalcFov(float fov);

	// main template requirements

	static const std::map<SemanticName, codshared::TextureType> semanticToTextureType;

	static float getCameraFov();
	static Vector3 getCameraPosition();
	static Vector3 getCameraRotation();
	static void pauseDemo();
	static void resumeDemo();
	static Vector3 unpackPackedUnitVec(const uint32_t packed);
	static shared::iwd_handler assetHandler;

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
};
