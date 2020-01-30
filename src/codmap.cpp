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
};
