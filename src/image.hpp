#pragma once

#include "codmap.hpp"

#define D3D9_IMAGE_FORMAT D3DXIFF_DDS
#define D3D11_IMAGE_FORMAT D3DX11_IFF_DDS

#define IMAGE_FORMAT_STRING ".dds"

#define CUBEMAP_WIDTH 4096
#define CUBEMAP_HEIGHT 2048

namespace Image
{
#ifdef X86
	namespace D3D9
	{
		extern void exportImage(const std::string& filepath, const Codmap::Texture* texture);
		extern void exportNormalmap(const std::string& filepath, const Codmap::Texture* texture);
		extern void exportCubeMapEqui(const std::string& filepath, const Codmap::Texture* texture);
		extern void exportCubeMap(const std::string& filepath,	const Codmap::Texture* texture);
	}
#endif

	namespace D3D11
	{
		extern void exportImage(const std::string& filepath, const Codmap::Texture* texture);
		extern void exportNormalmap(const std::string& filepath, const Codmap::Texture* texture);
		//extern void exportCubeMapEqui(const std::string& filepath, const Codmap::Texture* texture);
		//extern void exportCubeMap(const std::string& filepath, const Codmap::Texture* texture);
	}
}