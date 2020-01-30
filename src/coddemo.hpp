#pragma once

#include "image.hpp"
#include "shared.hpp"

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

	enum EntityType : uint8_t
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

	struct Texture
	{
		uint32_t nameIndex;
		shared::TextureType type;
	};

	struct Material
	{
		uint32_t nameIndex;
		uint8_t sortKey;
		uint32_t flags;

		std::vector<Texture> textures;

		void write(std::ofstream& file);
	};

	struct Bone
	{
		uint32_t nameIndex;
		int16_t parent;
		Vector3 pos;
		Vector3 rot;

		void write(std::ofstream& file);
	};

	struct BoneWeight
	{
		uint16_t boneIndex;
		float weight;
	};

	struct Vertex
	{
		Vector3 pos;
		Vector3 normal;
		Vector2 uv;
		uint8_t color[4];

		std::vector<BoneWeight> boneWeights;

		void write(std::ofstream& file);
	};

	struct Triangle
	{
		uint16_t indices[3];
	};

	struct Surface
	{
		uint32_t materialIndex;
		
		std::vector<Vertex> vertices;
		std::vector<Triangle> triangles;

		void write(std::ofstream& file);
	};

	struct XModel
	{
		uint32_t nameIndex;

		std::vector<Bone> bones;
		std::vector<Surface> surfaces;

		void write(std::ofstream& file);
	};

	extern std::ofstream outputFile;
	extern std::filesystem::path outputFilePath;

	extern bool isRecording;
	extern bool isWritingFrame;
	
	extern uint32_t frameTime;
	extern size_t currentFrame;
	extern std::array<Frame, 16> frameBuffer;

	extern util::table xmodelNameTable;
	extern util::table materialNameTable;
	extern util::table stringTable;

	template<typename COD>
	bool record_start()
	{
		std::string demoName = shared::getDemoName<COD>();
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

		xmodelNameTable.clear();
		materialNameTable.clear();
		stringTable.clear();

		uint64_t timeStamp = std::time(nullptr);
		std::ostringstream filename;
		filename << demoName << "_" << std::uppercase << std::hex << timeStamp << "." << COD::EXTENSION_DEMO;
		outputFilePath = COD::DIRECTORY / MAIN_DIRECTORY / filename.str();

		std::filesystem::create_directories(outputFilePath.parent_path());
		if (!std::filesystem::exists(outputFilePath.parent_path()))
		{
			printf("Failed to create directory: %s!\n", outputFilePath.parent_path().string().c_str());
			printf("Failed to start recording!\n");
			return false;
		}

		outputFile = std::ofstream(outputFilePath, std::ios::binary);

		util::write(outputFile, timeStamp);
		util::write(outputFile, FORMATVERSION);

		DWORD volumeSerial = 0;
		GetVolumeInformation("c:\\", NULL, 0, &volumeSerial, NULL, NULL, NULL, 0);
		util::write(outputFile, (uint64_t)(volumeSerial ^ 0x392855AB5FCDE32C));

		util::write(outputFile, (uint8_t)COD::GAME_ID);
		util::write(outputFile, (uint32_t)stringTable.insert(demoName));
		util::write(outputFile, (uint32_t)stringTable.insert(shared::getMapName<COD>()));

		currentFrame = 0;
		isRecording = true;

		return true;
	}

	template<typename COD>
	Material getMaterial(std::string name)
	{
		auto material = (typename COD::Material*)COD::DB_FindXAssetHeader(COD::XAssetType::MATERIAL, name);
		Material result;

		if (!material)
		{
			printf("Failed to load %s\n", name.c_str());
			return result;
		}

		result.nameIndex = stringTable.insert(name);
		result.sortKey = material->sortKey;
		result.flags = material->flags;

		result.textures.reserve(material->textureCount);
		for (auto i = decltype(material->textureCount){0}; i < material->textureCount; i++)
		{
			Texture texture;

			auto it = COD::semanticToTextureType.find(material->textures[i].semantic);
			if (it == COD::semanticToTextureType.end())
			{
				texture.type = shared::TextureType::TT_UNKNOWN;
			}
			else
			{
				texture.type = it->second;
			}
			
			typename COD::GfxImage* gfxImage;
			if (texture.type == shared::TextureType::TT_WATER)
			{
				gfxImage = material->textures[i].info.water->map->image;
			}
			else
			{
				gfxImage = material->textures[i].info.image;
			}
			
			texture.nameIndex = stringTable.insert(gfxImage->name);

			result.textures.push_back(texture);
		}

		return result;
	}

	template<typename COD>
	XModel getXModel(std::string name)
	{
		auto xmodel = (typename COD::XModel*)COD::DB_FindXAssetHeader(COD::XAssetType::XMODEL, name);
		XModel result;

		if (!xmodel)
		{
			printf("Failed to load %s\n", name.c_str());
			return result;
		}

		result.nameIndex = stringTable.insert(name);

		result.bones.reserve(xmodel->boneCount);
		for (auto i = decltype(xmodel->boneCount){0}; i < xmodel->boneCount; i++)
		{
			Bone bone;

			std::string boneName = COD::SL_ConvertToString(xmodel->boneNames[i]);
			if (boneName.empty())
			{
				boneName = (i == 0) ? "tag_origin" : "tag_" + std::to_string(i);
			}
			bone.nameIndex = stringTable.insert(boneName);

			bone.parent = i < xmodel->rootBoneCount ? i - 1 : i - xmodel->parentList[i - xmodel->rootBoneCount];

			bone.pos = xmodel->baseMats[i].pos;
			bone.rot = util::quaternionToEulerXModelBone(xmodel->baseMats[i].rot);

			result.bones.push_back(bone);
		}

		auto surfaceCount = xmodel->lodInfo[COD::HIGHEST_LOD].surfaceCount;
		result.surfaces.reserve(surfaceCount);
		for (auto i = decltype(surfaceCount){0}; i < surfaceCount; i++)
		{
			Surface surface;

			surface.materialIndex = materialNameTable.insert(xmodel->materials[i]->name);

			auto vertexCount = xmodel->surfaces[i].vertCount;
			surface.vertices.reserve(vertexCount);
			for (auto j = decltype(vertexCount){0}; j < vertexCount; j++)
			{
				Vertex vertex;

				vertex.pos = xmodel->surfaces[i].verts[j].pos;
				vertex.normal = COD::unpackPackedUnitVec(xmodel->surfaces[i].verts[j].normal);
				vertex.uv = shared::unpackPackedTexCoords(xmodel->surfaces[i].verts[j].uv);
				
				for (uint8_t k = 0; k < 4; k++)
				{
					vertex.color[k] = xmodel->surfaces[i].verts[j].color[k];
				}

				surface.vertices.push_back(vertex);
			}

			size_t vertexIndex = 0;
			auto vertListCount = xmodel->surfaces[i].vertListCount;
			for (auto j = decltype(vertListCount){0}; j < vertListCount; j++)
			{
				auto vertCount = xmodel->surfaces[i].vertList[j].vertCount;
				for (auto k = decltype(vertCount){0}; k < vertCount; k++)
				{
					BoneWeight weight;

					weight.boneIndex = xmodel->surfaces[i].vertList[j].boneOffset / 64;
					weight.weight = 1.0f;

					surface.vertices[vertexIndex].boneWeights.push_back(weight);

					vertexIndex++;
				}
			}

			uint16_t weigthDataIndex = 0;
			auto blendBonesMax = sizeof(xmodel->surfaces[i].weightCounts) / sizeof(xmodel->surfaces[i].weightCounts[0]);
			for (auto boneCount = decltype(blendBonesMax){1}; boneCount <= blendBonesMax; boneCount++)
			{
				auto weightCount = xmodel->surfaces[i].weightCounts[boneCount - 1];
				for (auto j = decltype(weightCount){0}; j < weightCount; j++)
				{
					surface.vertices[vertexIndex].boneWeights.resize(boneCount);

					surface.vertices[vertexIndex].boneWeights[0].boneIndex = xmodel->surfaces[i].vertsBlend[weigthDataIndex] / 64;
					surface.vertices[vertexIndex].boneWeights[0].weight = 1.0f;

					weigthDataIndex++;

					for (auto k = decltype(blendBonesMax){1}; k < boneCount; k++)
					{
						surface.vertices[vertexIndex].boneWeights[k].boneIndex = xmodel->surfaces[i].vertsBlend[weigthDataIndex] / 64;
						float weight = (float)xmodel->surfaces[i].vertsBlend[weigthDataIndex + 1] / (float)UINT16_MAX;

						weigthDataIndex += 2;

						surface.vertices[vertexIndex].boneWeights[k].weight = weight;
						surface.vertices[vertexIndex].boneWeights[0].weight -= weight;
					}

					vertexIndex++;
				}
			}

			auto triCount = xmodel->surfaces[i].triCount;
			surface.triangles.reserve(triCount);
			for (auto j = decltype(triCount){0}; j < triCount; j++)
			{
				Triangle triangle;

				triangle.indices[0] = xmodel->surfaces[i].indices[j * 3 + 0];
				triangle.indices[1] = xmodel->surfaces[i].indices[j * 3 + 1];
				triangle.indices[2] = xmodel->surfaces[i].indices[j * 3 + 2];

				surface.triangles.push_back(triangle);
			}

			result.surfaces.push_back(surface);
		}

		return result;
	}

	template<typename COD>
	void record_stop()
	{
		isRecording = false;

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
		
		util::write(outputFile, (uint32_t)xmodelNameTable.size());
		for (auto& xmodelName : xmodelNameTable)
		{
			getXModel<COD>(xmodelName).write(outputFile);
		}

		std::unordered_set<shared::ExportImage> images;

		util::write(outputFile, (uint32_t)materialNameTable.size());
		for (auto& materialName : materialNameTable)
		{
			Material material = getMaterial<COD>(materialName);
			material.write(outputFile);

			for (auto& texture : material.textures)
			{
				shared::ExportOptions options = shared::ExportOptions::EO_NONE;
				if (texture.type == shared::TextureType::TT_NORMAL)
				{
					options = shared::ExportOptions::EO_NORMAL;
				}

				images.insert({ stringTable[texture.nameIndex], options });
			}
		}

		util::write(outputFile, (uint32_t)stringTable.size());
		for (auto& string : stringTable)
		{
			util::write(outputFile, string);
		}

		printf("\r                                                                               ");
		printf("\rRecorded %s [%06lu] [%6.1f MiB]\n", outputFilePath.filename().string().c_str(), currentFrame, outputFile.tellp() / (float)util::MIB_IN_BYTES);

		shared::exportImages<COD>(images, COD::DIRECTORY / TEXTURE_DIRECTORY);

		outputFile.close();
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

					entity.nameIndex = stringTable.insert(util::va("pov_%s", COD::clientInfo[entityID].name));
					entity.type = entity.type = EntityType::POV;
				}
				else
				{
					dobj = COD::Com_GetClientDObj(entityID);

					switch (centity->type)
					{
					case COD::EntityType::ENTTYPE_PLAYER:
						entity.nameIndex = stringTable.insert(util::va("player_%s", COD::clientInfo[entityID].name));
						entity.type = EntityType::PLAYER;
						break;

					case COD::EntityType::ENTTYPE_CORPSE:
						entity.nameIndex = stringTable.insert(util::va("corpse_%s", COD::clientInfo[centity->parentEntity].name));
						entity.type = EntityType::CORPSE;
						break;

					case COD::EntityType::ENTTYPE_WEAPON:
						entity.nameIndex = stringTable.insert(util::va("weapon_%04i", entityID));
						entity.type = EntityType::WEAPON;
						break;

					case COD::EntityType::ENTTYPE_PROJECTILE:
						entity.nameIndex = stringTable.insert(util::va("projectile_%04i", entityID));
						entity.type = EntityType::PROJECTILE;
						break;

					case COD::EntityType::ENTTYPE_PROP:
						entity.nameIndex = stringTable.insert(util::va("prop_%04i", entityID));
						entity.type = EntityType::PROP;
						break;

					case COD::EntityType::ENTTYPE_INVALID:
						continue;

					default:
						//printf("unknown entity type %i", centity->type);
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

			printf("\rRecording %s [%06lu] [%6.1f MiB]", outputFilePath.filename().string().c_str(), currentFrame, outputFile.tellp() / 1048576.0f);
		}
	}
}