#include "stdafx.hpp"
#include "coddemo.hpp"

namespace coddemo
{
	bool isRecording = false;
	uint32_t frameTime = 20;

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

		util::write<uint16_t>(file, (uint16_t)this->bones.size());
		for (auto& bone : this->bones)
		{
			bone.write(file);
		}

		util::write<uint8_t>(file, (uint8_t)this->attachments.size());
		for (auto& attachment : this->attachments)
		{
			attachment.write(file);
		}
	}

	void EntityFrame::write(std::ofstream& file)
	{
		util::write(file, this->nameIndex);
		util::write<uint8_t>(file, this->type);

		this->pos.write(file);
		this->rot.write(file);

		util::write<uint8_t>(file, (uint8_t)this->models.size());
		for (auto& model : this->models)
		{
			model.write(file);
		}
	}

	void Frame::write(std::ofstream& file)
	{
		this->camera.write(file);

		util::write<uint16_t>(file, (uint16_t)this->entities.size());
		for (auto& entity : this->entities)
		{
			entity.write(file);
		}
	}
}