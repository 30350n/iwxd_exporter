#pragma once

#include "codshared.hpp"

namespace merge
{
	extern void splitSurfaces(std::vector<codshared::Surface>& surfaces, std::vector<codshared::Material>& materials, codshared::progress& progress);
	extern void generateAABBs(std::vector<codshared::Surface>& surfaces);
	extern void mergeSurfaces(std::vector<codshared::Surface>& surfaces, codshared::progress& progress);
	extern void combineSurfaces(std::vector<codshared::Surface>& surfaces, codshared::progress& progress);
	extern void sortMaterials(std::vector<codshared::Surface>& surfaces, std::vector<codshared::Material>& materials, codshared::progress& progress);

	extern void merge(std::vector<codshared::Surface>& surfaces, std::vector<codshared::Material>& materials);
}