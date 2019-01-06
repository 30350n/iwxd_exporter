#pragma once

#include "codmap.hpp"

#ifdef X86
#define IMAGE_FORMAT D3DXIFF_DDS
#else
#define IMAGE_FORMAT D3DX11_IFF_DDS
#endif

#define IMAGE_FORMAT_STRING ".dds"

#define CUBEMAP_WIDTH 4096
#define CUBEMAP_HEIGHT 2048

namespace Image
{
	extern void exportImage(const std::string& filepath, const Codmap::Texture* texture);
	extern void exportNormalmap(const std::string& filepath, const Codmap::Texture* texture);
	extern void exportCubeMapEqui(const std::string& filepath, const Codmap::Texture* texture);
	extern void exportCubeMap(const std::string& filepath,	const Codmap::Texture* texture);
}