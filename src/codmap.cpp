#include "stdafx.hpp"
#include "codmap.hpp"

namespace codmap
{
	void Texture::write(std::ofstream& file)
	{
		util::write(file, this->name);
		util::write(file, this->type);
	}

	void Material::write(std::ofstream& file)
	{
		util::write(file, this->name);
		util::write(file, this->sortKey);
		util::write(file, this->flags);

		util::write(file, this->textureCount);
		for (uint8_t i = 0; i < this->textureCount; i++)
		{
			this->textures[i].write(file);
		}
	}

	void Surface::write(std::ofstream& file)
	{
		// materials

		util::write(file, this->materialCount);
		for (auto& materialIndex : this->materialIndices)
		{
			util::write(file, materialIndex);
		}

		// vertices

		util::write(file, (uint32_t)this->vertices.size());
		for (auto& vertex : this->vertices)
		{
			vertex.pos.write(file);
			vertex.normal.write(file);

			for (uint8_t i = 0; i < this->materialCount; i++)
			{
				vertex.uvs[i].write(file);

				for (auto& channel : vertex.colors[i])
				{
					util::write(file, channel);
				}
			}
		}

		// faces

		util::write(file, (uint32_t)this->triangles.size());
		for (auto& triangle : this->triangles)
		{
			util::write(file, triangle.indices[0]);
			util::write(file, triangle.indices[1]);
			util::write(file, triangle.indices[2]);
		}
	}

	void XModel::write(std::ofstream& file)
	{
		util::write(file, this->name);

		util::write(file, (uint16_t)this->surfaces.size());
		for (auto& surface : this->surfaces)
		{
			this->write(file);
		}

		util::write(file, (uint32_t)this->instances.size());
		for (auto& instance : this->instances)
		{
			instance.pos.write(file);
			instance.rot.write(file);
			util::write(file, instance.scale);
		}
	}

	void Sky::write(std::ofstream& file)
	{
		this->skyTexture.write(file);
		this->sunColor.write(file);
		util::write(file, sunIntensity);
		this->sunRotation.write(file);
	}

	void World::write(std::ofstream& file)
	{
		util::write(file, this->name);
		this->sky.write(file);

		util::write(file, (uint32_t)this->materials.size());
		for (auto& material : this->materials)
		{
			material.write(file);
		}

		util::write(file, (uint32_t)this->xmodels.size());
		for (auto& xmodel : this->xmodels)
		{
			xmodel.write(file);
		}

		util::write(file, (uint32_t)this->surfaces.size());
		for (auto& surface : this->surfaces)
		{
			surface.write(file);
		}
	}

	/*void exportCodmap(World world)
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

		exportImage_t exportImage;
		exportImage_t exportNormalmap;
		exportImage_t exportCubeMap;
		exportImage_t exportCubeMapEqui;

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
	}*/
};
