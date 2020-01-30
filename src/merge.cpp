#include "stdafx.hpp"
#include "merge.hpp"

namespace Merge
{
	inline bool compareVertices(codmap::Vertex& vertex1, codmap::Vertex& vertex2)
	{
		return vertex1.pos == vertex2.pos && vertex1.normal == vertex2.normal;
	}

	inline bool comparetriangles(codmap::Surface& surface1, codmap::Surface& surface2, uint32_t face1, uint32_t face2)
	{
		return compareVertices(surface1.vertices[surface1.triangles[face1].indices[0]], surface2.vertices[surface2.triangles[face2].indices[0]]) &&
			   compareVertices(surface1.vertices[surface1.triangles[face1].indices[1]], surface2.vertices[surface2.triangles[face2].indices[1]]) &&
			   compareVertices(surface1.vertices[surface1.triangles[face1].indices[2]], surface2.vertices[surface2.triangles[face2].indices[2]]);
	}

	void mergetriangles(codmap::Surface& surface1, codmap::Surface& surface2, uint32_t face1, uint32_t face2, codmap::Surface& destSurface)
	{
		assert(surface1.materialCount + surface2.materialCount <= MAX_LAYERS);
		
		codmap::Triangle newTriangle;

		for (uint32_t i = 0; i < 3; i++)
		{
			codmap::Vertex newVertex;

			memcpy(&newVertex, &surface1.vertices[surface1.triangles[face1].indices[i]], sizeof(codmap::Vertex));
			memcpy(&newVertex.uvs[surface1.materialCount], &surface2.vertices[surface2.triangles[face2].indices[i]].uvs, sizeof(Vector2) * surface2.materialCount);
			memcpy(&newVertex.colors[surface1.materialCount], &surface2.vertices[surface2.triangles[face2].indices[i]].colors, sizeof(uint8_t) * 4 * surface2.materialCount);

			newTriangle.indices[i] = (uint32_t)destSurface.vertices.size();

			for (uint32_t j = 0; j < destSurface.vertices.size(); j++)
			{
				if (compareVertices(newVertex, destSurface.vertices[j]))
				{
					newTriangle.indices[i] = j;
					break;
				}
			}

			if (newTriangle.indices[i] == destSurface.vertices.size())
			{
				destSurface.vertices.push_back(newVertex);
			}
		}

		destSurface.triangles.push_back(newTriangle);
	}

	void removeUnusedVertices(codmap::Surface& surface)
	{
		std::vector<bool> used;
		used.resize(surface.vertices.size());

		for (auto& face : surface.triangles)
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

		for (auto& face : surface.triangles)
		{
			face.indices[0] = indexRemap[face.indices[0]];
			face.indices[1] = indexRemap[face.indices[1]];
			face.indices[2] = indexRemap[face.indices[2]];
		}
	}

	void generateAABB(codmap::Surface& surface)
	{
		surface.aabb.max = surface.vertices[0].pos;
		surface.aabb.min = surface.vertices[0].pos;

		for (uint32_t i = 0; i < surface.vertices.size(); i++)
		{
			for (uint32_t j = 0; j < 3; j++)
			{
				surface.aabb.max[j] = max(surface.aabb.max[j], surface.vertices[i].pos[j]);
				surface.aabb.min[j] = min(surface.aabb.min[j], surface.vertices[i].pos[j]);
			}
		}
	}

	bool intersect(codmap::AABB& a, codmap::AABB& b)
	{
		return (a.min[0] <= b.max[0] && a.max[0] >= b.min[0]) &&
			(a.min[1] <= b.max[1] && a.max[1] >= b.min[1]) &&
			(a.min[2] <= b.max[2] && a.max[2] >= b.min[2]);
	}

	void splitSurface(codmap::Surface& surface, codmap::Surface& result)
	{
		result.materialCount = 1;

		std::vector<uint32_t> removabletriangles1;

		for (uint32_t face1 = 0; face1 < surface.triangles.size(); face1++)
		{
			for (uint32_t face2 = face1 + 1; face2 < surface.triangles.size(); face2++)
			{
				if (comparetriangles(surface, surface, face1, face2))
				{
					mergetriangles(surface, surface, face1, face2, result);
					removabletriangles1.push_back(face1);
					break;
				}
			}
		}

		std::reverse(removabletriangles1.begin(), removabletriangles1.end());

		for (uint32_t i = 0; i < removabletriangles1.size(); i++)
		{
			surface.triangles.erase(surface.triangles.begin() + removabletriangles1[i]);
		}
	}

	void mergesurfaces(codmap::Surface& surface1, codmap::Surface& surface2, codmap::Surface& result)
	{
		result.materialCount = surface1.materialCount + surface2.materialCount;
		memcpy(result.materialIndices, surface1.materialIndices, sizeof(uint32_t) * surface1.materialCount);
		memcpy(&result.materialIndices[surface1.materialCount], surface2.materialIndices, sizeof(uint32_t) * surface2.materialCount);

		std::vector<uint32_t> removabletriangles1;

		for (uint32_t face1 = 0; face1 < surface1.triangles.size(); face1++)
		{
			uint32_t matchedFace;
			bool matched = false;

			for (uint32_t face2 = 0; face2 < surface2.triangles.size(); face2++)
			{
				if (comparetriangles(surface1, surface2, face1, face2))
				{
					mergetriangles(surface1, surface2, face1, face2, result);

					matchedFace = face2;
					matched = true;
				}
			}

			if (matched)
			{
				removabletriangles1.push_back(face1);
				surface2.triangles.erase(surface2.triangles.begin() + matchedFace);
			}
		}

		std::reverse(removabletriangles1.begin(), removabletriangles1.end());

		for (uint32_t i = 0; i < removabletriangles1.size(); i++)
		{
			surface1.triangles.erase(surface1.triangles.begin() + removabletriangles1[i]);
		}
	}

	bool canBeMerged(codmap::Surface& surface1, codmap::Surface& surface2)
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

	void mergeWorld(codmap::World& world)
	{
		// split surfaces

		std::vector<codmap::Surface> newsurfaces;
		for (uint32_t i = 0; i < world.surfaces.size(); i++)
		{
			codmap::Surface newSurface;
			splitSurface(world.surfaces[i], newSurface);

			if (newSurface.vertices.size() > 0)
			{
				std::string materialName = world.materials[world.surfaces[i].materialIndices[0]].name + "_2";

				auto it = std::find_if(world.materials.begin(), world.materials.end(), [materialName](const codmap::Material& material) { return material.name == materialName; });
				if (it == world.materials.end())
				{
					codmap::Material newMaterial = world.materials[world.surfaces[i].materialIndices[0]];
					newMaterial.name += "_2";

					newSurface.materialIndices[0] = (uint32_t)world.materials.size();
					world.materials.push_back(newMaterial);
				}
				else
				{
					newSurface.materialIndices[0] = (uint32_t)std::distance(world.materials.begin(), it);
				}

				newsurfaces.push_back(newSurface);
			}
		}

		for (codmap::Surface surface : newsurfaces)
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
				codmap::Surface& surface1 = world.surfaces[i];
				codmap::Surface& surface2 = world.surfaces[j];

				if (canBeMerged(surface1, surface2))
				{
					codmap::Surface newSurface;

					mergesurfaces(surface1, surface2, newSurface);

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

		std::vector<uint32_t> emptysurfaces;

		for (uint32_t i = 0; i < world.surfaces.size(); i++)
		{
			removeUnusedVertices(world.surfaces[i]);

			if (world.surfaces[i].vertices.size() == 0)
			{
				emptysurfaces.push_back(i);
			}
		}

		std::reverse(emptysurfaces.begin(), emptysurfaces.end());

		for (uint32_t index : emptysurfaces)
		{
			world.surfaces.erase(world.surfaces.begin() + index);
		}

		// sort material indices

		std::vector<codmap::Surface*> allsurfaces;

		for (uint32_t i = 0; i < world.surfaces.size(); i++)
		{
			allsurfaces.push_back(&world.surfaces[i]);
		}

		for (uint32_t i = 0; i < world.xmodels.size(); i++)
		{
			for (uint32_t j = 0; j < world.xmodels[i].surfaces.size(); j++)
			{
				allsurfaces.push_back(&world.xmodels[i].surfaces[j]);
			}
		}

		for (codmap::Surface* surface : allsurfaces)
		{
			std::sort(std::begin(surface->materialIndices), std::end(surface->materialIndices), 
				[world](const uint32_t& a, const uint32_t& b)
			{
				return world.materials[a].sortKey < world.materials[b].sortKey;
			});
		}
	}
};