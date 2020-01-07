#include "stdafx.hpp"
#include "coddemo.hpp"

namespace coddemo
{
	std::ofstream outputFile;
	std::filesystem::path outputFilePath;

	bool isRecording = false;
	bool isWritingFrame = false;

	uint32_t frameTime = 20;
	size_t currentFrame;
	std::array<Frame, 16> frameBuffer;

	util::table xmodelNameTable;
	util::table materialNameTable;
	util::table stringTable;

	void CameraFrame::write(std::ofstream& file)
	{
		util::write(file, this->fov);
		this->pos.write(file);
		this->rot.write(file);
	}

	void BoneFrame::write(std::ofstream& file)
	{
		util::write(file, this->nameIndex);
		this->pos.write(file);
		this->rot.write(file);
	}

	void AttachmentFrame::write(std::ofstream& file)
	{
		util::write(file, this->attachmentModelIndex);
		util::write(file, this->attachmentBoneNameIndex);
	}

	void ModelFrame::write(std::ofstream& file)
	{
		util::write(file, this->xmodelIndex);

		util::write(file, (uint16_t)this->bones.size());
		for (auto& bone : this->bones)
		{
			bone.write(file);
		}

		util::write(file, (uint8_t)this->attachments.size());
		for (auto& attachment : this->attachments)
		{
			attachment.write(file);
		}
	}

	void EntityFrame::write(std::ofstream& file)
	{
		util::write(file, this->nameIndex);
		util::write(file, this->type);

		this->pos.write(file);
		this->rot.write(file);

		util::write(file, (uint8_t)this->models.size());
		for (auto& model : this->models)
		{
			model.write(file);
		}
	}

	void Frame::write(std::ofstream& file)
	{
		util::write(file, (uint8_t)1);

		this->camera.write(file);

		util::write(file, (uint16_t)this->entities.size());
		for (auto& entity : this->entities)
		{
			entity.write(file);
		}
	}

	void Material::write(std::ofstream& file)
	{
		util::write(file, this->nameIndex);
		util::write(file, this->sortKey);
		util::write(file, this->flags);

		util::write(file, (uint8_t)this->textures.size());
		for (auto& texture : this->textures)
		{
			util::write(file, texture.nameIndex);
			util::write<uint8_t>(file, texture.type);
		}
	}

	void Bone::write(std::ofstream& file)
	{
		util::write(file, this->nameIndex);
		util::write(file, this->parent);
		this->pos.write(file);
		this->rot.write(file);
	}

	void Vertex::write(std::ofstream& file)
	{
		this->pos.write(file);
		this->normal.write(file);
		this->uv.write(file);

		for (auto& channel : this->color)
		{
			util::write(file, channel);
		}

		util::write(file, (uint8_t)this->boneWeights.size());
		for (auto& weight : this->boneWeights)
		{
			util::write(file, weight.boneIndex);
			util::write(file, weight.weight);
		}
	}

	void Surface::write(std::ofstream& file)
	{
		util::write(file, this->materialIndex);

		util::write(file, (uint32_t)this->vertices.size());
		for (auto& vertex : this->vertices)
		{
			vertex.write(file);
		}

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
		util::write(file, this->nameIndex);

		util::write(file, (uint16_t)this->bones.size());
		for (auto& bone : this->bones)
		{
			bone.write(file);
		}

		util::write(file, (uint16_t)this->surfaces.size());
		for (auto& surface : this->surfaces)
		{
			surface.write(file);
		}
	}
}