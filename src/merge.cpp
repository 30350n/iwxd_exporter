#include "stdafx.hpp"
#include "codmap.hpp"
#include "merge.hpp"

namespace Merge
{
	inline bool compareVertices(Codmap::Vertex& vertex1, Codmap::Vertex& vertex2)
	{
		return (memcmp(vertex1.pos, vertex2.pos, sizeof(float) * 3) == 0) && (memcmp(vertex1.normal, vertex2.normal, sizeof(float) * 3) == 0);
	}

	inline bool compareFaces(Codmap::Surface& surface1, Codmap::Surface& surface2, uint32_t face1, uint32_t face2)
	{
		return compareVertices(surface1.vertices[surface1.faces[face1].indices[0]], surface2.vertices[surface2.faces[face2].indices[0]]) &&
			   compareVertices(surface1.vertices[surface1.faces[face1].indices[1]], surface2.vertices[surface2.faces[face2].indices[1]]) &&
			   compareVertices(surface1.vertices[surface1.faces[face1].indices[2]], surface2.vertices[surface2.faces[face2].indices[2]]);
	}

	void mergeFaces(Codmap::Surface& surface1, Codmap::Surface& surface2, uint32_t face1, uint32_t face2, Codmap::Surface& destSurface)
	{
		assert(surface1.materialCount + surface2.materialCount <= MAX_LAYERS);
		
		Codmap::Face newFace;

		for (uint32_t i = 0; i < 3; i++)
		{
			Codmap::Vertex newVertex;

			memcpy(&newVertex, &surface1.vertices[surface1.faces[face1].indices[i]], sizeof(Codmap::Vertex));
			memcpy(&newVertex.uvs[surface1.materialCount], &surface2.vertices[surface2.faces[face2].indices[i]].uvs, sizeof(Codmap::UV) * surface2.materialCount);
			memcpy(&newVertex.colors[surface1.materialCount], &surface2.vertices[surface2.faces[face2].indices[i]].colors, sizeof(uint8_t) * 4 * surface2.materialCount);

			newFace.indices[i] = (uint32_t)destSurface.vertices.size();

			for (uint32_t j = 0; j < destSurface.vertices.size(); j++)
			{
				if (compareVertices(newVertex, destSurface.vertices[j]))
				{
					newFace.indices[i] = j;
					break;
				}
			}

			if (newFace.indices[i] == destSurface.vertices.size())
			{
				destSurface.vertices.push_back(newVertex);
			}
		}

		destSurface.faces.push_back(newFace);
	}

	void removeUnusedVertices(Codmap::Surface& surface)
	{
		std::vector<bool> used;
		used.resize(surface.vertices.size());

		for (auto& face : surface.faces)
		{
			used[face.indices[0]] = true;
			used[face.indices[1]] = true;
			used[face.indices[2]] = true;
		}

		std::vector<uint32_t> indexRemap;
		indexRemap.resize(surface.vertices.size());
		std::vector<uint32_t> removableVertices;

		for (uint32_t i = 0; i < surface.vertices.size(); i++)
		{
			if (!used[i])
			{
				removableVertices.push_back(i);
			}

			indexRemap[i] = i - (uint32_t)removableVertices.size();
		}

		std::reverse(removableVertices.begin(), removableVertices.end());

		for (uint32_t index : removableVertices)
		{
			surface.vertices.erase(surface.vertices.begin() + index);
		}

		for (auto& face : surface.faces)
		{
			face.indices[0] = indexRemap[face.indices[0]];
			face.indices[1] = indexRemap[face.indices[1]];
			face.indices[2] = indexRemap[face.indices[2]];
		}
	}

	void generateAABB(Codmap::Surface& surface)
	{
		memcpy(surface.aabb.maxs, surface.vertices[0].pos, sizeof(float) * 3);
		memcpy(surface.aabb.mins, surface.vertices[0].pos, sizeof(float) * 3);

		for (uint32_t i = 0; i < surface.vertices.size(); i++)
		{
			for (uint32_t j = 0; j < 3; j++)
			{
				surface.aabb.maxs[j] = max(surface.aabb.maxs[j], surface.vertices[i].pos[j]);
				surface.aabb.mins[j] = min(surface.aabb.mins[j], surface.vertices[i].pos[j]);
			}
		}
	}

	bool intersect(Codmap::AABB& a, Codmap::AABB& b)
	{
		return (a.mins[0] <= b.maxs[0] && a.maxs[0] >= b.mins[0]) &&
			(a.mins[1] <= b.maxs[1] && a.maxs[1] >= b.mins[1]) &&
			(a.mins[2] <= b.maxs[2] && a.maxs[2] >= b.mins[2]);
	}

	void splitSurface(Codmap::Surface& surface, Codmap::Surface& result)
	{
		result.materialCount = 1;

		std::vector<uint32_t> removableFaces1;

		for (uint32_t face1 = 0; face1 < surface.faces.size(); face1++)
		{
			for (uint32_t face2 = face1 + 1; face2 < surface.faces.size(); face2++)
			{
				if (compareFaces(surface, surface, face1, face2))
				{
					mergeFaces(surface, surface, face1, face2, result);
					removableFaces1.push_back(face1);
					break;
				}
			}
		}

		std::reverse(removableFaces1.begin(), removableFaces1.end());

		for (uint32_t i = 0; i < removableFaces1.size(); i++)
		{
			surface.faces.erase(surface.faces.begin() + removableFaces1[i]);
		}
	}

	void mergeSurfaces(Codmap::Surface& surface1, Codmap::Surface& surface2, Codmap::Surface& result)
	{
		result.materialCount = surface1.materialCount + surface2.materialCount;
		memcpy(result.materialIndices, surface1.materialIndices, sizeof(uint32_t) * surface1.materialCount);
		memcpy(&result.materialIndices[surface1.materialCount], surface2.materialIndices, sizeof(uint32_t) * surface2.materialCount);

		std::vector<uint32_t> removableFaces1;

		for (uint32_t face1 = 0; face1 < surface1.faces.size(); face1++)
		{
			uint32_t matchedFace;
			bool matched = false;

			for (uint32_t face2 = 0; face2 < surface2.faces.size(); face2++)
			{
				if (compareFaces(surface1, surface2, face1, face2))
				{
					mergeFaces(surface1, surface2, face1, face2, result);

					matchedFace = face2;
					matched = true;
				}
			}

			if (matched)
			{
				removableFaces1.push_back(face1);
				surface2.faces.erase(surface2.faces.begin() + matchedFace);
			}
		}

		std::reverse(removableFaces1.begin(), removableFaces1.end());

		for (uint32_t i = 0; i < removableFaces1.size(); i++)
		{
			surface1.faces.erase(surface1.faces.begin() + removableFaces1[i]);
		}
	}

	bool canBeMerged(Codmap::Surface& surface1, Codmap::Surface& surface2)
	{
		// check for same materials

		for (uint8_t i = 0; i < surface1.materialCount; i++)
		{
			for (uint8_t j = 0; j < surface2.materialCount; j++)
			{
				if (surface1.materialIndices[i] == surface2.materialIndices[j])
				{
					return false;
				}
			}
		}

		// check for intersection

		if (intersect(surface1.aabb, surface2.aabb))
		{
			return true;
		}
		else
		{
			return false;
		}
	}

	void mergeWorld(Codmap::World& world)
	{
		// split surfaces

		std::vector<Codmap::Surface> newSurfaces;
		for (uint32_t i = 0; i < world.surfaces.size(); i++)
		{
			Codmap::Surface newSurface;
			splitSurface(world.surfaces[i], newSurface);

			if (newSurface.vertices.size() > 0)
			{
				std::string materialName = world.materials[world.surfaces[i].materialIndices[0]].name + "_2";

				auto iterator = std::find_if(world.materials.begin(), world.materials.end(), [materialName](const Codmap::Material& material) { return material.name == materialName; });
				if (iterator == world.materials.end())
				{
					Codmap::Material newMaterial = world.materials[world.surfaces[i].materialIndices[0]];
					newMaterial.name += "_2";

					newSurface.materialIndices[0] = (uint32_t)world.materials.size();
					world.materials.push_back(newMaterial);
				}
				else
				{
					newSurface.materialIndices[0] = (uint32_t)std::distance(world.materials.begin(), iterator);
				}

				newSurfaces.push_back(newSurface);
			}
		}

		for (Codmap::Surface surface : newSurfaces)
		{
			world.surfaces.push_back(surface);
		}

		// generate aabbs

		uint32_t surfaceCount = (uint32_t)world.surfaces.size();
		
		for (uint32_t i = 0; i < surfaceCount; i++)
		{
			generateAABB(world.surfaces[i]);
		}

		// merge surfaces

		for (uint32_t i = 0; i < surfaceCount; i++)
		{
			for (uint32_t j = i; j < surfaceCount; j++)
			{
				Codmap::Surface& surface1 = world.surfaces[i];
				Codmap::Surface& surface2 = world.surfaces[j];

				if (canBeMerged(surface1, surface2))
				{
					Codmap::Surface newSurface;

					mergeSurfaces(surface1, surface2, newSurface);

					if (newSurface.vertices.size() > 0)
					{
						generateAABB(newSurface);
						world.surfaces.push_back(newSurface);
						surfaceCount++;
					}
				}
			}
		}

		// remove unused vertices

		std::vector<uint32_t> emptySurfaces;

		for (uint32_t i = 0; i < world.surfaces.size(); i++)
		{
			removeUnusedVertices(world.surfaces[i]);

			if (world.surfaces[i].vertices.size() == 0)
			{
				emptySurfaces.push_back(i);
			}
		}

		std::reverse(emptySurfaces.begin(), emptySurfaces.end());

		for (uint32_t index : emptySurfaces)
		{
			world.surfaces.erase(world.surfaces.begin() + index);
		}

		// sort material indices

		std::vector<Codmap::Surface*> allSurfaces;

		for (uint32_t i = 0; i < world.surfaces.size(); i++)
		{
			allSurfaces.push_back(&world.surfaces[i]);
		}

		for (uint32_t i = 0; i < world.xmodels.size(); i++)
		{
			for (uint32_t j = 0; j < world.xmodels[i].surfaces.size(); j++)
			{
				allSurfaces.push_back(&world.xmodels[i].surfaces[j]);
			}
		}

		for (Codmap::Surface* surface : allSurfaces)
		{
			std::sort(std::begin(surface->materialIndices), std::end(surface->materialIndices), 
				[world](const uint32_t& a, const uint32_t& b)
			{
				return world.materials[a].sortKey < world.materials[b].sortKey;
			});
		}
	}
};