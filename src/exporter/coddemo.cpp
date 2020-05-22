#include <stdafx.hpp>
#include "coddemo.hpp"

namespace coddemo
{
	std::ofstream outputFile;
	std::filesystem::path outputFilePath;

	bool isRecording = false;
	bool isWritingFrame = false;

	uint32_t frameTime;
	size_t currentFrame;
	std::array<Frame, 16> frameBuffer;

	codshared::string_table xmodelNameTable;
	codshared::string_table materialNameTable;
	codshared::string_table stringTable;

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
}