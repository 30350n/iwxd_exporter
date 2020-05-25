#pragma once

#include "image.hpp"
#include "codshared.hpp"
#include "merge.hpp"

namespace coddemo
{
	const uint8_t FORMATVERSION = 6;
	const std::filesystem::path MAIN_DIRECTORY = "recordings";
	const std::filesystem::path TEXTURE_DIRECTORY = MAIN_DIRECTORY / "textures";

	struct CameraFrame
	{
		float fov;
		Vector3 pos;
		Vector3 rot;

		void write(std::ofstream& file);
	};

	enum EntityType:uint8_t
	{
		POV,
		PLAYER,
		CORPSE,
		PROJECTILE,
		WEAPON,
		PROP,
	};

	struct BoneFrame
	{
		uint32_t nameIndex;
		Vector3 pos;
		Vector3 rot;

		void write(std::ofstream& file);
	};

	struct AttachmentFrame
	{
		uint32_t attachmentModelIndex;
		uint32_t attachmentBoneNameIndex;

		void write(std::ofstream& file);
	};

	struct ModelFrame
	{
		uint32_t xmodelIndex;
		std::vector<BoneFrame> bones;
		std::vector<AttachmentFrame> attachments;

		void write(std::ofstream& file);
	};

	struct EntityFrame
	{
		uint32_t nameIndex;
		EntityType type;

		Vector3 pos;
		Vector3 rot; //TODO make this quaternion

		std::vector<ModelFrame> models;

		void write(std::ofstream& file);
	};

	struct Frame
	{
		CameraFrame camera;
		std::vector<EntityFrame> entities;

		void write(std::ofstream& file);
	};

	struct demo_progress
	{
		codshared::progress read;
		codshared::progress mergeXModels;
		codshared::progress write;
		codshared::progress exportImages;

		void reset()
		{
			this->read.reset();
			this->mergeXModels.reset();
			this->write.reset();
			this->exportImages.reset();
		}
	};

	extern std::ofstream outputFile;
	extern std::filesystem::path outputFilePath;

	extern bool isRecording;
	extern bool isWritingFrame;
	
	extern uint32_t frameTime;
	extern size_t currentFrame;
	extern std::array<Frame, 16> frameBuffer;

	extern codshared::string_table xmodelNameTable;
	extern codshared::string_table materialNameTable;
	extern codshared::string_table stringTable;

	template<typename COD>
	std::string getDemoName()
	{
		return util::sanitized(COD::getDemoName());
	}

	template<typename COD>
	bool isDemoLoaded()
	{
		std::string demoName = getDemoName<COD>();
		return demoName != "";
	}

	template<typename COD>
	void setTimescale(float timescale)
	{
		auto timescaleDvar = COD::Dvar_FindVar("timescale");
		timescaleDvar->current.value = timescale;
	}

	template<typename COD>
	void rewindDemo()
	{
		std::string command = "demo \"" + std::string(COD::demoName) + "\"";
		COD::Cbuf_AddText(command);
	}

	template<typename COD>
	void record_start()
	{
		xmodelNameTable.clear();
		materialNameTable.clear();
		stringTable.clear();

		std::string demoName = getDemoName<COD>();
		uint64_t timeStamp = std::time(nullptr);
		std::stringstream filename;
		filename << demoName << "_" << std::uppercase << std::hex << timeStamp << "." << COD::EXTENSION_DEMO;
		outputFilePath = COD::DIRECTORY / MAIN_DIRECTORY / filename.str();

		std::filesystem::create_directories(outputFilePath.parent_path());
		if (!std::filesystem::exists(outputFilePath.parent_path()))
		{
#ifdef _DEBUG
			printf("Failed to create directory: %s!\n", outputFilePath.parent_path().string().c_str());
			printf("Failed to start recording!\n");
#endif
			return;
		}

		outputFile = std::ofstream(outputFilePath, std::ios::binary);

		util::write(outputFile, timeStamp);
		util::write(outputFile, FORMATVERSION);
		util::write(outputFile, util::getHWID());
		util::write(outputFile, (uint8_t)COD::GAME_ID);

		util::write(outputFile, (uint32_t)stringTable.insert(demoName));
		util::write(outputFile, (uint32_t)stringTable.insert(codshared::getMapName<COD>() + "." + COD::EXTENSION_MAP));

		currentFrame = 0;
		isRecording = true;
	}

	template<typename COD>
	void record_stop(bool merge, demo_progress& progress)
	{
		progress.reset();

		isRecording = false;

		COD::pauseDemo();

		while (isWritingFrame)
		{
			Sleep(10);
		}

		// write remaining frames

		for (uint8_t i = 0; i < currentFrame % frameBuffer.size(); i++)
		{
			frameBuffer[i].write(outputFile);
		}

		util::write(outputFile, (uint8_t)0);

		progress.read.setGoal(xmodelNameTable.size() + materialNameTable.size());

		std::vector<codshared::XModel> xmodels;
		xmodels.reserve(xmodelNameTable.size());
		for (auto& xmodelName : xmodelNameTable)
		{
			xmodels.push_back(codshared::getXModelByName<COD>(xmodelName, materialNameTable));
			progress.read++;
		}

		std::unordered_set<codshared::ExportImage> images;
		std::vector<codshared::Material> materials;
		materials.reserve(materialNameTable.size());
		for (auto& materialName : materialNameTable)
		{
			codshared::Material material = codshared::getMaterialByName<COD>(materialName);
			materials.push_back(material);

			for (uint8_t i = 0; i < material.textureCount; i++)
			{
				auto& texture = material.textures[i];
				codshared::ExportOptions options = codshared::ExportOptions::EO_NONE;
				if (texture.type == codshared::TextureType::TT_NORMAL)
				{
					options = codshared::ExportOptions::EO_NORMAL;
				}

				images.insert({ texture.name, options });
			}

			progress.read++;
		}

		progress.read.done = true;

		if (merge)
		{
			progress.mergeXModels.setGoal(xmodels.size());
			for (auto& xmodel : xmodels)
			{
				merge::merge(xmodel.surfaces, materials);
				progress.mergeXModels++;
			}
			progress.mergeXModels.done = true;
		}

		std::function<void(std::ofstream&, std::string)> writeString = [&](std::ofstream& file, std::string value)
		{
			util::write(file, (uint32_t)stringTable.insert(value));
		};

		progress.write.setGoal(xmodels.size() + materials.size() + stringTable.size());

		util::write(outputFile, (uint32_t)xmodels.size());
		for (auto& xmodel : xmodels)
		{
			xmodel.write(outputFile, true, writeString);
			progress.write++;
		}

		util::write(outputFile, (uint32_t)materials.size());
		for (auto& material : materials)
		{
			material.write(outputFile, writeString);
			progress.write++;
		}
		
		util::write(outputFile, (uint32_t)stringTable.size());
		for (auto& string : stringTable)
		{
			util::write(outputFile, string);
			progress.write++;
		}

		progress.write.done = true;

		codshared::exportImages<COD>(images, COD::DIRECTORY / TEXTURE_DIRECTORY, progress.exportImages);

		outputFile.close();

		COD::resumeDemo();
	}

	template<typename COD>
	Frame getFrame()
	{
		Frame frame;

		frame.camera.fov = COD::getCameraFov();
		frame.camera.pos = COD::getCameraPosition();
		frame.camera.rot = COD::getCameraRotation();

		if (!COD::Dvar_FindVar("cg_thirdperson")->current.enabled)
		{
			frame.camera.fov += 16;
			frame.camera.rot[0] += PI / 2;
		}

		for (auto entityID = decltype(COD::ENTITY_COUNT){0}; entityID < COD::ENTITY_COUNT; entityID++)
		{
			auto centity = &COD::cg_entities[entityID];
			typename COD::DObj* dobj = nullptr;

			if (centity->currentValid)
			{
				EntityFrame entity;

				entity.pos = centity->lerpOrigin;
				entity.rot = Vector3::radians(centity->lerpAngles);
				std::swap(entity.rot[1], entity.rot[2]);

				if (entityID == COD::cg->clientNum && !COD::Dvar_FindVar("cg_thirdperson")->current.enabled)
				{
					if (centity->weapon)
					{
						dobj = COD::cg_weapons[0x11 * centity->weapon];
					}

					entity.nameIndex = stringTable.insert(std::string("pov_") + COD::clientInfo[entityID].name);
					entity.type = entity.type = EntityType::POV;
				}
				else
				{
					dobj = COD::Com_GetClientDObj(entityID);

					std::stringstream ss;
					ss << std::setw(4) << std::setfill('0') << entityID;
					std::string entityIDString = ss.str();

					switch (centity->type)
					{
						case COD::EntityType::ENTTYPE_PLAYER:
							entity.nameIndex = stringTable.insert("player_" + util::sanitized(COD::clientInfo[entityID].name));
							entity.type = EntityType::PLAYER;
							break;

						case COD::EntityType::ENTTYPE_CORPSE:
							entity.nameIndex = stringTable.insert("corpse_" + util::sanitized(COD::clientInfo[centity->parentEntity].name));
							entity.type = EntityType::CORPSE;
							break;

						case COD::EntityType::ENTTYPE_WEAPON:
							entity.nameIndex = stringTable.insert("weapon_" + entityIDString);
							entity.type = EntityType::WEAPON;
							break;

						case COD::EntityType::ENTTYPE_PROJECTILE:
							entity.nameIndex = stringTable.insert("projectile_" + entityIDString);
							entity.type = EntityType::PROJECTILE;
							break;

						case COD::EntityType::ENTTYPE_PROP:
							entity.nameIndex = stringTable.insert("prop_" + entityIDString);
							entity.type = EntityType::PROP;
							break;

						case COD::EntityType::ENTTYPE_INVALID:
							continue;

						default:
							continue;
					}
				}

				if (dobj && dobj->modelCount > 0)
				{
					Matrix4x4 objWorldMatrix = Matrix4x4(entity.pos, Vector3(entity.rot));

					uint32_t dobjBoneOffset = 0;
					for (auto i = decltype(dobj->modelCount){0}; i < dobj->modelCount; i++)
					{
						auto xmodel = dobj->models[i];
						ModelFrame model;

						model.xmodelIndex = xmodelNameTable.insert(xmodel->name);

						model.bones.reserve(xmodel->boneCount);
						for (auto j = decltype(xmodel->boneCount){0}; j < xmodel->boneCount; j++)
						{
							BoneFrame bone;

							bone.nameIndex = stringTable.insert(COD::SL_ConvertToString(xmodel->boneNames[j]));

							Matrix4x4 boneWorldMatrix = COD::CG_DObjGetWorldBoneMatrix(centity, dobj, j + dobjBoneOffset);

							Matrix3x3 restRotation = Matrix3x3::fromEuler(util::quaternionToEulerXModelBone(xmodel->baseMats[j].rot));
							Matrix4x4 boneRestMatrix = util::MatrixFromCodData(xmodel->baseMats[j].pos, restRotation);

							Matrix4x4 bonePoseMatrix;
							if (j >= xmodel->rootBoneCount)
							{
								int32_t parentBone = j - xmodel->parentList[j - xmodel->rootBoneCount];

								Matrix4x4 parentWorldMatrix = COD::CG_DObjGetWorldBoneMatrix(centity, dobj, parentBone + dobjBoneOffset);

								Matrix3x3 parentRestRotation = Matrix3x3::fromEuler(util::quaternionToEulerXModelBone(xmodel->baseMats[parentBone].rot));
								Matrix4x4 parentRestMatrix = util::MatrixFromCodData(xmodel->baseMats[parentBone].pos, parentRestRotation);

								bonePoseMatrix = util::WorldToPose(objWorldMatrix, boneWorldMatrix, boneRestMatrix, parentWorldMatrix, parentRestMatrix);
							}
							else
							{
								bonePoseMatrix = util::WorldToPose(objWorldMatrix, boneWorldMatrix, boneRestMatrix);
							}

							bonePoseMatrix.deconstruct(bone.pos, bone.rot);

							model.bones.push_back(bone);
						}

						// TODO: attachments

						entity.models.push_back(model);
						dobjBoneOffset += xmodel->boneCount;
					}
				}

				frame.entities.push_back(entity);
			}
		}

		return frame;
	}

	template<typename COD>
	void record_frame()
	{
		if (isRecording)
		{
			size_t frameBufferPosition = currentFrame % frameBuffer.size();

			frameBuffer[frameBufferPosition] = getFrame<COD>();
			currentFrame++;

			if (frameBufferPosition == frameBuffer.size() - 1)
			{
				isWritingFrame = true;

				for (auto& frame : frameBuffer)
				{
					frame.write(outputFile);
				}

				isWritingFrame = false;
			}
		}
	}
}