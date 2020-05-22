#include <stdafx.hpp>
#include "codshared.hpp"

namespace codshared
{
	void Material::write(std::ofstream& file, std::function<void(std::ofstream& file, std::string value)> writeString)
	{
		writeString(file, this->name);
		util::write(file, this->sortKey);
		util::write(file, this->flags);

		util::write(file, this->textureCount);
		for (uint8_t i = 0; i < this->textureCount; i++)
		{
			writeString(file, this->textures[i].name);
			util::write(file, this->textures[i].type);
		}
	}

	bool Color::operator==(const Color& rhs) const
	{
		return this->r == rhs.r && this->g == rhs.g && this->b == rhs.b && this->a == rhs.a;
	}

	void Color::write(std::ofstream& file)
	{
		util::write(file, this->r);
		util::write(file, this->g);
		util::write(file, this->b);
		util::write(file, this->a);
	}

	bool Vertex::operator==(const Vertex& rhs) const
	{
		return this->pos == rhs.pos && this->normal == rhs.normal;
	}

	void Surface::write(std::ofstream& file, bool writeWeights)
	{
		util::write(file, this->materialCount);
		for (uint8_t i = 0; i < this->materialCount; i++)
		{
			util::write(file, this->materialIndices[i]);
		}

		util::write(file, (uint32_t)this->vertices.size());
		for (auto& vertex : this->vertices)
		{
			vertex.pos.write(file);
			vertex.normal.write(file);

			for (uint8_t i = 0; i < this->materialCount; i++)
			{
				vertex.uvs[i].write(file);
				vertex.vcs[i].write(file);
			}

			if (writeWeights)
			{
				util::write(file, (uint8_t)vertex.boneWeights.size());
				for (auto& weight : vertex.boneWeights)
				{
					util::write(file, weight.boneIndex);
					util::write(file, weight.weight);
				}
			}
		}

		util::write(file, (uint32_t)this->triangles.size());
		for (auto& triangle : this->triangles)
		{
			util::write(file, triangle.indices[0]);
			util::write(file, triangle.indices[1]);
			util::write(file, triangle.indices[2]);
		}
	}

	void XModel::write(std::ofstream& file, bool writeBones, std::function<void(std::ofstream& file, std::string value)> writeString)
	{
		writeString(file, this->name);

		if (writeBones)
		{
			util::write(file, (uint16_t)this->bones.size());
			for (auto& bone : this->bones)
			{
				writeString(file, bone.name);
				util::write(file, bone.parent);
				bone.pos.write(file);
				bone.rot.write(file);
			}
		}

		util::write(file, (uint16_t)this->surfaces.size());
		for (auto& surface : this->surfaces)
		{
			surface.write(file, writeBones);
		}
	}

	progress& progress::operator++()
	{
		this->current++;
		return *this;
	}

	progress progress::operator++(int)
	{
		progress temp = *this;
		this->operator++();
		return temp;
	}

	void progress::setCurrent(size_t current)
	{
		this->current = current;
	}

	void progress::setGoal(size_t goal)
	{
		this->goal = goal;
	}

	void progress::get(size_t& currentProgress, size_t& totalProgress)
	{
		currentProgress = this->done ? this->goal : std::min(this->current, this->goal);
		totalProgress = this->goal;
	}

	void progress::reset()
	{
		this->current = 0;
		this->goal = 0;
		this->done = false;
	}
}