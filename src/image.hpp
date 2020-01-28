#pragma once

#include <DirectXTex.h>

namespace image
{
	extern void patchNormalmap(std::unique_ptr<DirectX::ScratchImage>& img);
	extern std::unique_ptr<DirectX::ScratchImage> load_iwi(const std::filesystem::path& iwiPath);

/*#ifdef X86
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
	}*/
}