#include "stdafx.hpp"
#include "codmap.hpp"
#include "merge.hpp"

namespace Merge
{
	inline bool compareVertices(Codmap::Vertex& vertex1, Codmap::Vertex& vertex2)
	{
		return (memcmp(vertex1.pos, vertex2.pos, sizeof(float) * 3) == 0) && (memcmp(vertex1.normal, vertex2.normal, sizeof(float) * 3) == 0);
		/*return pow(vertex1.pos[0] - vertex2.pos[0], 2) < 0.0001 &&
			   pow(vertex1.pos[1] - vertex2.pos[1], 2) < 0.0001 &&
			   pow(vertex1.pos[2] - vertex2.pos[2], 2) < 0.0001 &&
			   pow(vertex1.normal[0] - vertex2.normal[0], 2) < 0.001 &&
			   pow(vertex1.normal[1] - vertex2.normal[1], 2) < 0.001 &&
			   pow(vertex1.normal[2] - vertex2.normal[2], 2) < 0.001;*/
	}

	inline bool compareFaces(Codmap::Surface& surface1, Codmap::Surface& surface2, uint32_t face1, uint32_t face2)
	{
		return compareVertices(surface1.vertices[surface1.faces[face1].indices[0]], surface2.vertices[surface2.faces[face2].indices[0]]) &&
			   compareVertices(surface1.vertices[surface1.faces[face1].indices[1]], surface2.vertices[surface2.faces[face2].indices[1]]) &&
			   compareVertices(surface1.vertices[surface1.faces[face1].indices[2]], surface2.vertices[surface2.faces[face2].indices[2]]);

		/*uint32_t hits = 0;

		for (uint32_t i = 0; i < 3; i++)
		{
			for (uint32_t j = 0; j < 3; j++)
			{
				if (compareVertices(surface1.vertices[surface1.faces[face1].indices[i]], surface2.vertices[surface2.faces[face2].indices[j]]))
				{
					hits++;
					break;
				}
			}
		}

		return hits == 3;*/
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

			newFace.indices[i] = destSurface.vertices.size();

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
		// generate aabbs

		uint32_t surfaceCount = world.surfaces.size();
		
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
						printf("\r[%i/%i] (j: %i)", i, surfaceCount, j);
					}
				}
			}
		}

		printf("\n");
	}
};