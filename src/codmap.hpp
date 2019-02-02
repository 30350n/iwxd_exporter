#pragma once

#define FILE_VERSION 3

#ifdef X86
#define MAX_LAYERS 8
#define MAX_TEXTURES 8
#else
#define MAX_LAYERS 1
#define MAX_TEXTURES 64
#endif

namespace Codmap
{
	enum GameID:uint8_t
	{
		IW3,
		IW4,
		IW5,
		T6,
		H1,
	};

	enum TextureType:uint8_t
	{
		TEXTURE_UNKNOWN,
		TEXTURE_COLOR,
		TEXTURE_NORMAL,
		TEXTURE_SPECULAR,
		TEXTURE_WATER,
		TEXTURE_HEIGHT,
		TEXTURE_OCCLUSION,
	};

	enum MapType:uint8_t
	{
		MAP_NONE,
		MAP_2D,
		MAP_3D,
		MAP_CUBE,
	};

	struct AABB
	{
		float mins[3];
		float maxs[3];
	};

	struct UV
	{
		float pos[2];
	};

	struct Vertex
	{
		float pos[3];
		float normal[3];
		UV uvs[MAX_LAYERS];
		uint8_t colors[MAX_LAYERS][4];
	};

	struct Face
	{
		uint32_t indices[3];
	};

	union D3DTexture
	{
#ifdef X86
		LPDIRECT3DTEXTURE9 map;
		LPDIRECT3DBASETEXTURE9 basemap;
		LPDIRECT3DCUBETEXTURE9 cubemap;
#else
		ID3D11Texture2D* map;
#endif
	};

	struct Texture
	{
		std::string name;
		TextureType textureType;
		MapType mapType;
		D3DTexture d3dTexture;
	};

	struct Material
	{
		std::string name;
		uint8_t sortKey;
		uint32_t bitFlags;

		uint8_t textureCount;
		Texture textures[MAX_TEXTURES];

		/*Material()
		{
			name = std::string();
			printf("CONSTRUCT\n");
		}*/
	};

	struct XModelInstance
	{
		float pos[3];
		float rot[3];
		float scale;
	};

	struct Surface
	{
		std::vector<Vertex> vertices;
		std::vector<Face> faces;
		uint8_t materialCount;
		uint32_t materialIndices[MAX_LAYERS];
		AABB aabb;

	};

	struct XModel
	{
		std::string name;
		std::vector<Surface> surfaces;
		std::vector<XModelInstance> instances;
	};

	struct Sky
	{
		Texture skyTexture;
		float sunColor[3];
		float sunIntensity;
		float sunRotation[3];
	};

	struct World
	{
		GameID game;
		std::string name;
		Sky sky;
		std::vector<Material> materials;
		std::vector<XModel> xmodels;
		std::vector<Surface> surfaces;
	};

	extern void exportCodmap(World world);
};
