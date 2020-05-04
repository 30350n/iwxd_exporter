#pragma once

#include "codshared.hpp"

namespace merge
{
	extern void splitSurfaces(std::vector<codshared::Surface>& surfaces, std::vector<codshared::Material>& materials, bool showProgress);
	extern void generateAABBs(std::vector<codshared::Surface>& surfaces);
	extern void mergeSurfaces(std::vector<codshared::Surface>& surfaces, bool showProgress);
	extern void combineSurfaces(std::vector<codshared::Surface>& surfaces, bool showProgress);
	extern void sortMaterials(std::vector<codshared::Surface>& surfaces, std::vector<codshared::Material>& materials);

	extern void merge(std::vector<codshared::Surface>& surfaces, std::vector<codshared::Material>& materials, bool showProgress);
}