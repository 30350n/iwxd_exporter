#include "stdafx.hpp"
#include "codmap.hpp"

namespace codmap
{
	void Model::write(std::ofstream& file)
	{
		this->xmodel.write(file, false, util::write<std::string>);

		util::write(file, (uint16_t)this->instances.size());
		for (auto& instance : this->instances)
		{
			instance.pos.write(file);
			instance.rot.write(file);
			util::write(file, instance.scale);
		}
	}

	void Sky::write(std::ofstream& file)
	{
		util::write(file, this->skyTexture.name);
		util::write(file, this->skyTexture.type);
		this->sunColor.write(file);
		util::write(file, sunIntensity);
		this->sunRotation.write(file);
	}

	void World::write(std::ofstream& file)
	{
		util::progress_bar progress = util::progress_bar(this->materials.size() + this->models.size() + this->surfaces.size(), "Writing File");

		util::write(file, this->name);
		this->sky.write(file);

		util::write(file, (uint32_t)this->materials.size());
		for (auto& material : this->materials)
		{
			material.write(file, util::write<std::string>);
			progress++;
		}

		util::write(file, (uint32_t)this->models.size());
		for (auto& model : this->models)
		{
			model.write(file);
			progress++;
		}

		util::write(file, (uint32_t)this->surfaces.size());
		for (auto& surface : this->surfaces)
		{
			surface.write(file, false);
			progress++;
		}

		progress.end();
	}
};
