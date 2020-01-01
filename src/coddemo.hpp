#pragma once

#define DEMO_FORMATVERSION 6

namespace coddemo
{
	extern bool isRecording;
	extern uint32_t frameTime;

	struct CameraFrame
	{
		float fov;
		Vector3 pos;
		Vector3 rot;

		void write(std::ofstream& file);
	};

	enum EntityType : uint8_t
	{
		Player,
		Corpse,
		Projectile,
		Weapon,
		Prop,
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
		Vector3 rot;

		std::vector<ModelFrame> models;

		void write(std::ofstream& file);
	};

	struct Frame
	{
		CameraFrame camera;
		std::vector<EntityFrame> entities;

		void write(std::ofstream& file);
	};

	struct XModel;

	struct TextureType
	{

	};

	struct Texture
	{
		std::string name;
		TextureType type;
	};

	struct Material
	{
		std::string name;
		uint8_t sortKey;
		uint32_t flags;

		std::vector<Texture> textures;
	};

	template<typename COD>
	std::string getDemoName()
	{
		std::string result = std::string((char*)COD::demoName_Address);

		for (size_t i = 0; i < result.size(); i++)
		{
			if (!isalnum(result[i]))
			{
				result[i] = '_';
			}
		}

		return result;
	}

	template<typename COD>
	bool record_start(std::filesystem::path directory)
	{
		std::string demoName = getDemoName<COD>();
		if (demoName == "")
		{
			printf("Failed to start recording: Load a demo first!\n");
			return false;
		}

		if (isRecording)
		{
			printf("Failed to start recording: Already recording!\n");
			return false;
		}

		uint64_t timeStamp = std::time(nullptr);
		std::filesystem::path path = directory / util::va("%s_%X.%s", demoName.c_str(), timeStamp, COD::extension_demo.c_str());

		COD::output = std::ofstream(path, std::ios::binary);

		util::write<uint64_t>(COD::output, timeStamp);
		util::write<uint8_t>(COD::output, DEMO_FORMATVERSION);

		DWORD volumeSerial = 0;
		GetVolumeInformation("c:\\", NULL, 0, &volumeSerial, NULL, NULL, NULL, 0);
		util::write<uint64_t>(COD::output, volumeSerial ^ 0x392855AB5FCDE32C);

		util::write<uint8_t>(COD::output, COD::gameID);

		isRecording = true;

		return true;
	}

	template<typename COD>
	void record_stop()
	{
		isRecording = false;

		while (COD::isWritingFrame) {}

		util::write<uint8_t>(COD::output, 0);

		util::write<uint32_t>(COD::output, COD::xmodelNameTable.size());
		for (auto& xmodelName : COD::xmodelNameTable)
		{
			printf("Writing model %s...\n", xmodelName.c_str());

			//IW3::LoadModel(modelTable[i], model);			
			//WriteModel(model);
		}

		util::write<uint32_t>(COD::output, COD::materialTable.size());
		for (auto& material : COD::materialTable)
		{
			printf("Writing material %s...\n", material.name.c_str());

			//WriteMaterial(materialTable[i]);
		}

		util::write<uint32_t>(COD::output, COD::stringTable.size());
		for (auto& string : COD::stringTable)
		{
			COD::output.write(string.c_str(), string.size() + 1);
		}

		printf("Closed file!\n");

		COD::output.flush();
		COD::output.close();
	}

	template<typename COD>
	Frame getFrame()
	{
		Frame frame;

		frame.camera.fov = COD::getCameraFov();
		frame.camera.pos = COD::getCameraPosition();
		frame.camera.rot = COD::getCameraRotation();

		for (auto entityID = decltype(COD::ENTITY_COUNT){0}; entityID < COD::ENTITY_COUNT; entityID++)
		{
			auto dobj = COD::Com_GetClientDObj(entityID);
			auto centity = &COD::cg_entities[entityID];

			if (dobj && dobj->modelCount > 0)
			{
				EntityFrame entity;

				switch (centity->type)
				{
					case COD::EntityType::ENTTYPE_PLAYER:
						entity.nameIndex = COD::stringTable.insert(COD::clientInfo[centity->clientNum].name);
						entity.type = EntityType::Player;
						break;

					case COD::EntityType::ENTTYPE_CORPSE:
						entity.nameIndex = COD::stringTable.insert(util::va("corpse_%04i", entityID));
						entity.type = EntityType::Corpse;
						break;

					case COD::EntityType::ENTTYPE_WEAPON:
						entity.nameIndex = COD::stringTable.insert(util::va("weapon_%04i", entityID));
						entity.type = EntityType::Weapon;
						break;

					case COD::EntityType::ENTTYPE_PROJECTILE:
						entity.nameIndex = COD::stringTable.insert(util::va("projectile_%04i", entityID));
						entity.type = EntityType::Projectile;
						break;

					case COD::EntityType::ENTTYPE_PROP:
						entity.nameIndex = COD::stringTable.insert(util::va("prop_%04i", entityID));
						entity.type = EntityType::Prop;
						break;

					default:
						printf("unknown entity type %i", centity->type);
						continue;
				}

				entity.pos = centity->lerpOrigin;
				entity.rot = Vector3::degrees(centity->lerpAngles);

				for (decltype(dobj->modelCount) i = 0; i < dobj->modelCount; i++)
				{
					auto xmodel = dobj->models[i];
					ModelFrame model;

					model.xmodelIndex = COD::xmodelNameTable.insert(xmodel->name);

					for (auto j = decltype(xmodel->boneCount){0}; j < xmodel->boneCount; j++)
					{
						BoneFrame bone;

						bone.nameIndex = COD::stringTable.insert(COD::SL_ConvertToString(xmodel->boneNames[j]));

						Matrix4x4 objWorldMatrix = Matrix4x4(entity.pos, Vector3(entity.rot));

						Vector3 position;
						Matrix3x3 rotation;
						COD::CG_DObjGetWorldBoneMatrix(centity, dobj, j, position, rotation);
						Matrix4x4 boneWorldMatrix = util::MatrixFromCodData(position, rotation);

						Matrix3x3 restRotation = Matrix3x3::fromEuler(util::quaternionToEulerXModelBone(xmodel->baseMats[j].rot));
						Matrix4x4 boneRestMatrix = util::MatrixFromCodData(xmodel->baseMats[j].pos, restRotation);

						Matrix4x4 bonePoseMatrix;
						if (j >= xmodel->rootBoneCount)
						{
							int32_t parentBone = j - xmodel->parentList[j - xmodel->rootBoneCount];

							Vector3 parentPosition;
							Matrix3x3 parentRotation;
							COD::CG_DObjGetWorldBoneMatrix(centity, dobj, parentBone, parentPosition, parentRotation);
							Matrix4x4 parentWorldMatrix = util::MatrixFromCodData(parentPosition, parentRotation);

							Vector3 euler2 = util::quaternionToEulerXModelBone(xmodel->baseMats[parentBone].rot);
							Matrix4x4 parentRestMatrix = Matrix3x3::fromEuler(euler2).transposed().to4x4();
							parentRestMatrix.setTranslation(xmodel->baseMats[parentBone].pos);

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
			if (COD::frameBuffer.size() == COD::frameBufferPosition)
			{
				COD::isWritingFrame = true;

				for (auto& frame : COD::frameBuffer)
				{
					frame.write(COD::output);
				}

				COD::isWritingFrame = false;
				COD::frameBufferPosition = 0;
			}

			COD::frameBuffer[COD::frameBufferPosition] = getFrame<COD>();
			COD::frameBufferPosition++;
		}
	}
}