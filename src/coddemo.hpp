#pragma once

namespace coddemo
{
	struct Frame;
	struct Camera;
	struct Entity;
	struct Model;
	struct Bone;
	struct Attachment;
	struct XModel;
	struct Material;

	template <typename T>
	class table
	{
		private:
			std::vector<T> data;

		public:
			size_t insert(T value);
			T operator[](size_t index) const;
			T& operator[](size_t index);
	};

	template <typename COD>
	Frame getFrame(table<std::string> xmodelNameTable, table<Material> materialTable, table<std::string> stringTable);

	struct Camera
	{
		float fov;
		float pos[3];
		float rot[3];
	};

	struct Frame
	{
		Camera camera;
		std::vector<Entity> entities;
	};

	enum EntityType : uint8_t
	{
		Player,
		Corpse,
		Projectile,
		Weapon,
		Prop,
	};

	struct Entity
	{
		uint32_t nameIndex;
		EntityType type;

		float pos[3];
		float rot[3];

		std::vector<Model> models;
	};

	struct Model
	{
		uint32_t xmodelIndex;
		std::vector<Bone> bones;
		std::vector<Attachment> attachments;
	};

	struct Bone
	{
		uint32_t nameIndex;
		float pos[3];
		float rot[3];
	};

	struct Attachment
	{
		uint32_t attachmentModelIndex;
		uint32_t attachmentBoneNameIndex;
	};

	struct XModel;
	struct Material;
}