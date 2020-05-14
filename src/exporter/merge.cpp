#include <stdafx.hpp>
#include "merge.hpp"

namespace merge
{
	inline bool compareTriangles(codshared::Surface& surface1, codshared::Surface& surface2, size_t face1, size_t face2)
	{
		auto& triangle1 = surface1.triangles[face1];
		auto& triangle2 = surface2.triangles[face2];

		return surface1.vertices[triangle1.indices[0]] == surface2.vertices[triangle2.indices[0]] &&
			   surface1.vertices[triangle1.indices[1]] == surface2.vertices[triangle2.indices[1]] &&
			   surface1.vertices[triangle1.indices[2]] == surface2.vertices[triangle2.indices[2]];
	}

	bool areAlreadyMerged(const codshared::Vertex& a, uint8_t aMaterialCount,
	                      const codshared::Vertex& b, uint8_t bMaterialCount,
	                      const codshared::Vertex& dest)
	{
		if (!(a == dest))
		{
			return false;
		}

		bool result = true;
		for (uint8_t i = 0; i < aMaterialCount; i++)
		{
			result = result && a.uvs[i] == dest.uvs[i] && a.vcs[i] == dest.vcs[i];
		}
		for (uint8_t i = 0; i < bMaterialCount; i++)
		{
			result = result && b.uvs[i] == dest.uvs[aMaterialCount + i] && b.vcs[i] == dest.vcs[aMaterialCount + i];
		}

		return result;
	}

	void moveTriangle(codshared::Surface& srcSurface, size_t tri, codshared::Surface& destSurface)
	{
		codshared::Triangle newTriangle;

		for (uint8_t i = 0; i < 3; i++)
		{
			auto& vertex = srcSurface.vertices[srcSurface.triangles[tri].indices[i]];

			bool found = false;
			for (size_t j = 0; j < destSurface.vertices.size(); j++)
			{
				auto& vertexDest = destSurface.vertices[j];
				if (vertex == vertexDest && vertex.uvs == vertexDest.uvs && vertex.vcs == vertexDest.vcs)
				{
					newTriangle.indices[i] = (uint16_t)j;
					found = true;
					break;
				}
			}

			if (!found)
			{
				newTriangle.indices[i] = (uint16_t)destSurface.vertices.size();
				destSurface.vertices.push_back(vertex);
			}
		}

		destSurface.triangles.push_back(newTriangle);
	}

	void mergeTriangles(codshared::Surface& surface1, codshared::Surface& surface2, size_t tri1, size_t tri2, codshared::Surface& destSurface)
	{
		codshared::Triangle newTriangle;

		for (uint8_t i = 0; i < 3; i++)
		{
			auto& vertex1 = surface1.vertices[surface1.triangles[tri1].indices[i]];
			auto& vertex2 = surface2.vertices[surface2.triangles[tri2].indices[i]];

			bool found = false;
			for (size_t j = 0; j < destSurface.vertices.size(); j++)
			{
				auto& vertexDest = destSurface.vertices[j];
				if (vertex1 == vertexDest && 
					areAlreadyMerged(vertex1, surface1.materialCount, vertex2, surface2.materialCount, vertexDest))
				{
					newTriangle.indices[i] = (uint16_t)j;
					found = true;
					break;
				}
			}

			if (!found)
			{
				codshared::Vertex newVertex = vertex1;

				for (uint8_t j = 0; j < surface2.materialCount; j++)
				{
					newVertex.uvs[surface1.materialCount + j] = vertex2.uvs[j];
					newVertex.vcs[surface1.materialCount + j] = vertex2.vcs[j];
				}

				newTriangle.indices[i] = (uint16_t)destSurface.vertices.size();
				destSurface.vertices.push_back(newVertex);
			}
		}

		destSurface.triangles.push_back(newTriangle);
	}

	void removeUnusedVertices(codshared::Surface& surface)
	{
		std::vector<bool> used;
		used.resize(surface.vertices.size());

		for (auto& face : surface.triangles)
		{
			used[face.indices[0]] = true;
			used[face.indices[1]] = true;
			used[face.indices[2]] = true;
		}

		std::vector<size_t> indexRemap;
		indexRemap.resize(surface.vertices.size());
		std::vector<size_t> removableVertices;

		for (size_t i = 0; i < surface.vertices.size(); i++)
		{
			if (!used[i])
			{
				removableVertices.push_back(i);
			}

			indexRemap[i] = i - removableVertices.size();
		}

		for (auto it = removableVertices.rbegin(); it < removableVertices.rend(); it++)
		{
			surface.vertices.erase(surface.vertices.begin() + *it);
		}

		for (auto& face : surface.triangles)
		{
			face.indices[0] = indexRemap[face.indices[0]];
			face.indices[1] = indexRemap[face.indices[1]];
			face.indices[2] = indexRemap[face.indices[2]];
		}
	}

	void generateAABB(codshared::Surface& surface)
	{
		surface.aabb.max = surface.vertices[0].pos;
		surface.aabb.min = surface.vertices[0].pos;

		for (size_t i = 0; i < surface.vertices.size(); i++)
		{
			for (uint8_t j = 0; j < 3; j++)
			{
				surface.aabb.max[j] = std::max(surface.aabb.max[j], surface.vertices[i].pos[j]);
				surface.aabb.min[j] = std::min(surface.aabb.min[j], surface.vertices[i].pos[j]);
			}
		}
	}

	bool intersectAABB(codshared::AABB& a, codshared::AABB& b)
	{
		return (a.min[0] <= b.max[0] && a.max[0] >= b.min[0]) &&
			   (a.min[1] <= b.max[1] && a.max[1] >= b.min[1]) &&
			   (a.min[2] <= b.max[2] && a.max[2] >= b.min[2]);
	}

	std::vector<codshared::Surface> splitSurface(codshared::Surface& surface)
	{
		std::vector<codshared::Surface> result;

		size_t triangleCount = surface.triangles.size();

		for (size_t tri1 = 0; tri1 < triangleCount; tri1++)
		{
			size_t resultIndex = 0;

			for (size_t tri2 = tri1 + 1; tri2 < triangleCount; tri2++)
			{
				size_t actualTri2 = tri2 - resultIndex;
				if (compareTriangles(surface, surface, tri1, actualTri2))
				{
					if (resultIndex >= result.size())
					{
						codshared::Surface newSurface;
						newSurface.materialCount = 1;
						result.push_back(newSurface);
					}

					codshared::Surface& currentResultSurface = result[resultIndex];
					moveTriangle(surface, actualTri2, currentResultSurface);
					surface.triangles.erase(surface.triangles.begin() + actualTri2);
					resultIndex++;
				}
			}

			triangleCount -= resultIndex;
		}

		return result;
	}

	codshared::Surface mergeSurfaces(codshared::Surface& surface1, codshared::Surface& surface2)
	{
		codshared::Surface result;

		result.materialCount = surface1.materialCount + surface2.materialCount;
		result.materialIndices = surface1.materialIndices;
		std::copy(surface2.materialIndices.begin(), surface2.materialIndices.begin() + surface2.materialCount, result.materialIndices.begin() + surface1.materialCount);

		std::vector<size_t> removableTriangles1;
		for (size_t face1 = 0; face1 < surface1.triangles.size(); face1++)
		{
			for (size_t face2 = 0; face2 < surface2.triangles.size(); face2++)
			{
				if (compareTriangles(surface1, surface2, face1, face2))
				{
					mergeTriangles(surface1, surface2, face1, face2, result);
					removableTriangles1.push_back(face1);
					surface2.triangles.erase(surface2.triangles.begin() + face2);
					break;
				}
			}
		}

		for (auto it = removableTriangles1.rbegin(); it < removableTriangles1.rend(); it++)
		{
			surface1.triangles.erase(surface1.triangles.begin() + *it);
		}

		return result;
	}

	bool canBeMerged(codshared::Surface& surface1, codshared::Surface& surface2)
	{
		if (!intersectAABB(surface1.aabb, surface2.aabb))
		{
			return false;
		}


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

		if (surface1.materialCount + surface2.materialCount > MAX_LAYERS)
		{
			printf("Warning: Can't merge surfaces (%i > MAXLAYERS)", surface1.materialCount + surface2.materialCount);
			return false;
		}

		return true;
	}

	void splitSurfaces(std::vector<codshared::Surface>& surfaces, std::vector<codshared::Material>& materials, bool showProgress)
	{
		util::progress_bar progress = util::progress_bar(surfaces.size(), "Splitting Surfaces");
		if (!showProgress)
		{
			progress.hide();
		}

		std::vector<codshared::Surface> newSurfaces;
		for (size_t i = 0; i < surfaces.size(); i++)
		{
			size_t nameSuffix = 2;
			for (auto& newSurface : splitSurface(surfaces[i]))
			{
				if (newSurface.vertices.size() > 0)
				{
					std::string materialName = materials[surfaces[i].materialIndices[0]].name + "_2";

					auto it = std::find_if(materials.begin(), materials.end(), [materialName](const codshared::Material & material) { return material.name == materialName; });
					if (it == materials.end())
					{
						codshared::Material newMaterial = materials[surfaces[i].materialIndices[0]];
						newMaterial.name += "_" + std::to_string(nameSuffix);
						nameSuffix++;

						newSurface.materialIndices[0] = (uint32_t)materials.size();
						materials.push_back(newMaterial);
					}
					else
					{
						newSurface.materialIndices[0] = (uint32_t)(it - materials.begin());
					}

					newSurfaces.push_back(newSurface);
				}
			}

			progress++;
		}

		for (codshared::Surface& surface : newSurfaces)
		{
			surfaces.push_back(surface);
		}

		progress.end();
	}

	void generateAABBs(std::vector<codshared::Surface>& surfaces)
	{
		for (auto& surface : surfaces)
		{
			generateAABB(surface);
		}
	}

	void mergeSurfaces(std::vector<codshared::Surface>& surfaces, bool showProgress)
	{
		util::progress_bar progress = util::progress_bar(surfaces.size(), "Merging Surfaces");
		if (!showProgress)
		{
			progress.hide();
		}

		size_t surfaceCount = surfaces.size();
		for (size_t i = 0; i < surfaceCount; i++)
		{
			for (size_t j = i; j < surfaceCount; j++)
			{
				codshared::Surface& surface1 = surfaces[i];
				codshared::Surface& surface2 = surfaces[j];

				if (canBeMerged(surface1, surface2))
				{
					codshared::Surface newSurface = mergeSurfaces(surface1, surface2);

					if (newSurface.vertices.size() > 0)
					{
						generateAABB(newSurface);
						surfaces.push_back(newSurface);
						surfaceCount++;
					}
				}
			}

			progress++;
		}

		std::vector<size_t> emptySurfaces;
		for (size_t i = 0; i < surfaces.size(); i++)
		{
			removeUnusedVertices(surfaces[i]);

			if (surfaces[i].vertices.size() == 0)
			{
				emptySurfaces.push_back(i);
			}
		}

		for (auto it = emptySurfaces.rbegin(); it < emptySurfaces.rend(); it++)
		{
			surfaces.erase(surfaces.begin() + *it);
		}

		progress.end();
	}

	void combineSurfaces(std::vector<codshared::Surface>& surfaces, bool showProgress)
	{
		util::progress_bar progress = util::progress_bar(surfaces.size(), "Combining Surfaces");
		if (!showProgress)
		{
			progress.hide();
		}

		for (auto surface1 = surfaces.begin(); surface1 < surfaces.end(); surface1++)
		{
			std::vector<codshared::AABB> currentAABBs;
			for (auto surface2 = surface1 + 1; surface2 < surfaces.end(); surface2++)
			{
				if (surface1->materialIndices == surface2->materialIndices)
				{
					bool isIntersecting = false;
					for (auto aabb : currentAABBs)
					{
						if (intersectAABB(aabb, surface2->aabb))
						{
							isIntersecting = true;
							break;
						}
					}

					if (isIntersecting)
					{
						for (size_t i = 0; i < surface2->triangles.size(); i++)
						{
							moveTriangle(*surface2, i, *surface1);
						}
					}
					else
					{
						uint16_t originalVertexCount = (uint16_t)surface1->vertices.size();
						surface1->vertices.reserve(surface1->vertices.size() + surface2->vertices.size());
						surface1->vertices.insert(surface1->vertices.end(), surface2->vertices.begin(), surface2->vertices.end());

						surface1->triangles.reserve(surface1->triangles.size() + surface2->triangles.size());
						for (auto triangle : surface2->triangles)
						{
							for (size_t i = 0; i < 3; i++)
							{
								triangle.indices[i] += originalVertexCount;
							}

							surface1->triangles.push_back(triangle);
						}
					}

					currentAABBs.push_back(surface2->aabb);
					surfaces.erase(surface2--);
					progress++;
				}
			}

			progress++;
		}

		progress.end();
	}

	void sortMaterials(std::vector<codshared::Surface>& surfaces, std::vector<codshared::Material>& materials)
	{
		for (codshared::Surface& surface : surfaces)
		{
			auto oldMaterialIndices = surface.materialIndices;
			std::sort(surface.materialIndices.begin(), surface.materialIndices.begin() + surface.materialCount,
				[materials](const uint32_t & a, const uint32_t & b)
			{
				return materials[a].sortKey < materials[b].sortKey;
			});

			std::array<uint8_t, MAX_LAYERS> materialIndexPermutationTable;
			for (uint8_t i = 0; i < surface.materialCount; i++)
			{
				auto it = std::find(oldMaterialIndices.begin(), oldMaterialIndices.begin() + surface.materialCount, surface.materialIndices[i]);
				materialIndexPermutationTable[i] = (uint8_t)(it - oldMaterialIndices.begin());
			}

			for (auto& vertex : surface.vertices)
			{
				auto oldUVs = vertex.uvs;
				auto oldVCs = vertex.vcs;
				for (uint8_t i = 0; i < surface.materialCount; i++)
				{
					vertex.uvs[i] = oldUVs[materialIndexPermutationTable[i]];
					vertex.vcs[i] = oldVCs[materialIndexPermutationTable[i]];
				}
			}
		}
	}

	void merge(std::vector<codshared::Surface>& surfaces, std::vector<codshared::Material>& materials, bool showProgress)
	{
		merge::splitSurfaces(surfaces, materials, showProgress);
		merge::generateAABBs(surfaces);
		merge::mergeSurfaces(surfaces, showProgress);
		merge::combineSurfaces(surfaces, showProgress);
		merge::sortMaterials(surfaces, materials);
	}
};