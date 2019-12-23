#include "stdafx.hpp"
#include "coddemo.hpp"

namespace coddemo
{
	template<typename COD>
	Frame getFrame(table<std::string> xmodelNameTable, table<Material> materialTable, table<std::string> stringTable)
	{
		Frame frame;

		frame.camera.fov = COD::getCameraFov();
		COD::getCameraPosition(frame.camera.pos);
		COD::getCameraRotation(frame.camera.rot);

		for (decltype(COD::ENTITY_COUNT) entityID = 0; entityID < COD::ENTITY_COUNT; entityID++)
		{
			auto dobj = COD::Com_GetClientDObj(entityID);
			auto centity = &COD::cg_entities[entityID];

			if (dobj && dobj->modelCount > 0)
			{
				Entity entity;

				switch (centity->entityType)
				{
					case COD::EntityType::Player:
						entity.nameIndex = stringTable.insert(COD::clientInfo[centity->clientNum].name);
						entity.type = EntityType::Player;
						break;

					case COD::EntityType::Corpse:
						entity.nameIndex = stringTable.insert(util::va("corpse_%04i", entityID));
						entity.type = EntityType::Corpse;
						break;

					case COD::EntityType::Weapon:
						entity.nameIndex = stringTable.insert(util::va("weapon_%04i", entityID));
						entity.type = EntityType::Weapon;
						break;

					case COD::EntityType::Projectile:
						entity.nameIndex = stringTable.insert(util::va("projectile_%04i", entityID));
						entity.type = EntityType::Projectile;
						break;

					case COD::EntityType::Prop:
						entity.nameIndex = stringTable.insert(util::va("prop_%04i", entityID));
						entity.type = EntityType::Prop;
						break;

					default:
						printf("unknown entity type %i", centity->entityType);
						continue;
				}

				entity.pos[0] = centity->lerpOrigin[0];
				entity.pos[1] = centity->lerpOrigin[1];
				entity.pos[2] = centity->lerpOrigin[2];

				Vector3 rotation = Vector3::degrees(centity->lerpAngles);
				entity.rot[0] = rotation[0];
				entity.rot[1] = rotation[2];
				entity.rot[2] = rotation[1];

				for (decltype(dobj->modelCount) i = 0; i < dobj->modelCount; i++)
				{
					auto xmodel = dobj->models[i];
					Model model;

					model.xmodelIndex = xmodelNameTable.insert(xmodel->name);

					for (decltype(xmodel->numBones) j = 0; j < xmodel->numBones; j++)
					{
						Bone bone;

						bone.nameIndex = stringTable.insert(COD::SL_ConvertToString(xmodel->boneNames[j]));

						Matrix4x4 objWorldMatrix = Matrix4x4(entity.pos, Vector3(entity.rot));

						Vector3 position;
						Matrix3x3 rotation;
						COD::CG_DObjGetWorldBoneMatrix(centity, dobj, j, position, rotation);
						Matrix4x4 boneWorldMatrix = util::MatrixFromCodData(position, rotation);

						Vector3 euler;
						util::quaternionToEulerXModelBone(xmodel.baseMats[j].rot, euler);
						Matrix4x4 boneRestMatrix = Matrix3x3::fromEuler(euler).transposed().to4x4();
						boneRestMatrix.setTranslation(xmodel.baseMats[j].pos);

						Matrix4x4 bonePoseMatrix;
						if (j >= xmodel.numRootBones)
						{
							int parentBone = j - xmodel.parentList[j - xmodel.numRootBones];

							Vector3 parentPosition;
							Matrix3x3 parentRotation;
							CG_DObjGetWorldBoneMatrix(centity, dobj, parentBone, parentPosition, parentRotation);
							Matrix4x4 parentWorldMatrix = util::MatrixFromCodData(parentPosition, parentRotation);

							Vector3 euler2;
							QuaternionToEulerXModelBone(xmodel.baseMats[parentBone].rot, euler2);
							Matrix4x4 parentRestMatrix = Matrix3x3::fromEuler(euler2).transposed().to4x4();
							parentRestMatrix.setTranslation(xmodel.baseMats[parentBone].pos);

							bonePoseMatrix = util::WorldToPose(objWorldMatrix, boneWorldMatrix, boneRestMatrix, parentWorldMatrix, parentRestMatrix);
						}
						else
						{
							bonePoseMatrix = util::WorldToPose(objWorldMatrix, boneWorldMatrix, boneRestMatrix);
						}

						Vector3 pos;
						Vector3 rot;
						bonePoseMatrix.deconstruct(pos, rot);

						bone.pos[0] = pos[0];
						bone.pos[1] = pos[1];
						bone.pos[2] = pos[2];

						bone.rot[0] = rot[0];
						bone.rot[1] = rot[1];
						bone.rot[2] = rot[2];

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

	template<class T>
	size_t table<T>::insert(T value)
	{
		auto iterator = std::find(this->data.begin(), this->data.end(), value);
		if (iterator != this->data.end())
		{
			return std::distance(this->data.begin(), iterator);
		}
		else
		{
			this->data.push_back(value);
			return this->data.size();
		}
	}

	template<class T>
	T table<T>::operator[](size_t index) const
	{
		return this->data[index];
	}

	template<class T>
	T& table<T>::operator[](size_t index)
	{
		return this->data[index];
	}
}