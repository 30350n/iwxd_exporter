#include "stdafx.hpp"
#include "image.hpp"
//#include "codmap.hpp"

namespace Codmap
{
	const std::string mapFolder = "COD3D\\maps\\";
	const std::string textureFolder = "COD3D\\maps\\textures\\";
	std::unordered_set<Texture*> textureSet;

	void writeTexture(std::ofstream& file, Texture& texture)
	{
		util::write(file, texture.name);
		util::write(file, texture.textureType);
		textureSet.insert(&texture);
	}

	void writeSurface(std::ofstream& file, Surface& surface)
	{
		// materials

		util::write(file, surface.materialCount);
		for (uint8_t i = 0; i < surface.materialCount; i++)
		{
			util::write(file, surface.materialIndices[i]);
		}

		// vertices

		util::write(file, (uint32_t)surface.vertices.size());
		for (size_t i = 0; i < surface.vertices.size(); i++)
		{
			util::write(file, surface.vertices[i].pos[0]);
			util::write(file, surface.vertices[i].pos[1]);
			util::write(file, surface.vertices[i].pos[2]);

			util::write(file, surface.vertices[i].normal[0]);
			util::write(file, surface.vertices[i].normal[1]);
			util::write(file, surface.vertices[i].normal[2]);

			util::write(file, surface.materialCount);
			for (uint8_t j = 0; j < surface.materialCount; j++)
			{
				util::write(file, surface.vertices[i].uvs[j].pos[0]);
				util::write(file, surface.vertices[i].uvs[j].pos[1]);

				util::write(file, surface.vertices[i].colors[j][0]);
				util::write(file, surface.vertices[i].colors[j][1]);
				util::write(file, surface.vertices[i].colors[j][2]);
				util::write(file, surface.vertices[i].colors[j][3]);
			}
		}

		// faces

		util::write(file, (uint32_t)surface.faces.size());
		for (size_t i = 0; i < surface.faces.size(); i++)
		{
			util::write(file, surface.faces[i].indices[0]);
			util::write(file, surface.faces[i].indices[1]);
			util::write(file, surface.faces[i].indices[2]);
		}
	}

	void exportCodmap(World world)
	{
		printf("exporting...\n");

		// create file

		//util::createDirectoryRec(mapFolder);
		//util::createDirectoryRec(textureFolder);

		std::string filename = mapFolder + world.name + ".iw3map";

		std::ofstream file;
		file.open(filename, std::ios::binary);

		// header

		uint64_t hwid = 4992049169566812498;

		util::write(file, (uint8_t)FILE_VERSION);
		util::write(file, (uint64_t)time(0));
		util::write(file, (uint64_t)hwid);

		// world

		util::write(file, (uint8_t)world.game);
		util::write(file, world.name);

		// skybox

		writeTexture(file, world.sky.skyTexture);
		util::write(file, world.sky.sunIntensity);

		util::write(file, world.sky.sunRotation[0]);
		util::write(file, world.sky.sunRotation[1]);
		util::write(file, world.sky.sunRotation[2]);

		util::write(file, world.sky.sunColor[0]);
		util::write(file, world.sky.sunColor[1]);
		util::write(file, world.sky.sunColor[2]);

		// materials

		util::write(file, (uint32_t)world.materials.size());
		for (size_t i = 0; i < world.materials.size(); i++)
		{
			util::write(file, world.materials[i].name);
			util::write(file, world.materials[i].sortKey);
			util::write(file, world.materials[i].bitFlags);

			util::write(file, world.materials[i].textureCount);
			for (uint8_t j = 0; j < world.materials[i].textureCount; j++)
			{
				writeTexture(file, world.materials[i].textures[j]);
			}
		}

		// xmodels

		util::write(file, (uint32_t)world.xmodels.size());
		for (size_t i = 0; i < world.xmodels.size(); i++)
		{
			util::write(file, world.xmodels[i].name);

			// surfaces

			util::write(file, (uint32_t)world.xmodels[i].surfaces.size());
			for (size_t j = 0; j < world.xmodels[i].surfaces.size(); j++)
			{
				writeSurface(file, world.xmodels[i].surfaces[j]);
			}

			// instances

			util::write(file, (uint32_t)world.xmodels[i].instances.size());
			for (size_t j = 0; j < world.xmodels[i].instances.size(); j++)
			{
				util::write(file, world.xmodels[i].instances[j].pos[0]);
				util::write(file, world.xmodels[i].instances[j].pos[1]);
				util::write(file, world.xmodels[i].instances[j].pos[2]);

				util::write(file, world.xmodels[i].instances[j].rot[0]);
				util::write(file, world.xmodels[i].instances[j].rot[1]);
				util::write(file, world.xmodels[i].instances[j].rot[2]);

				util::write(file, world.xmodels[i].instances[j].scale);
			}
		}

		// surfaces

		util::write(file, (uint32_t)world.surfaces.size());
		for (size_t i = 0; i < world.surfaces.size(); i++)
		{
			writeSurface(file, world.surfaces[i]);
		}

		file.close();

		// textures

		typedef void(*exportImage_t)(const std::string& filepath, const Codmap::Texture* texture);

		/*exportImage_t exportImage;
		exportImage_t exportNormalmap;
		exportImage_t exportCubeMap;
		exportImage_t exportCubeMapEqui;*/

#ifdef UNDEFINED //X86
		if (world.game == IW3 || world.game == IW4 || world.game == IW5)
		{
			exportImage = Image::D3D9::exportImage;
			exportNormalmap = Image::D3D9::exportNormalmap;
			exportCubeMap = Image::D3D9::exportCubeMap;
			exportCubeMapEqui = Image::D3D9::exportCubeMapEqui;
		}

		else
		{
			exportImage = Image::D3D11::exportImage;
			exportNormalmap = Image::D3D11::exportNormalmap;
			//exportCubeMap = Image::D3D11::exportCubeMap;
			//exportCubeMapEqui = Image::D3D11::exportCubeMapEqui;
		}
//#else
		exportImage = Image::D3D11::exportImage;
		exportNormalmap = Image::D3D11::exportNormalmap;
#endif

		for (auto texture : textureSet)
		{
			switch (texture->textureType)
			{
				case TEXTURE_COLOR:
				case TEXTURE_SPECULAR:
				case TEXTURE_HEIGHT:
				case TEXTURE_OCCLUSION:
					if (texture->mapType == MAP_CUBE)
					{
						//Image::exportImage(textureFolder, texture);
						//exportCubeMap(textureFolder, texture);
						//exportCubeMapEqui(textureFolder, texture);
					}
					else
					{
						//exportImage(textureFolder, texture);
					}
					break;
				
				case TEXTURE_NORMAL:
					//exportNormalmap(textureFolder, texture);
					break;
				
				case TEXTURE_WATER:
					//exportImage(textureFolder, texture);
					break;
			}
		}
	}
};
