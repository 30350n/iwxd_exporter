#pragma once

#include <DirectXTex.h>

namespace image
{
	extern void patchNormalmap(std::unique_ptr<DirectX::ScratchImage>& img);
	extern void patchCubemap(std::unique_ptr<DirectX::ScratchImage>& img);
	extern std::unique_ptr<DirectX::ScratchImage> load_iwi(const std::filesystem::path& iwiPath);
}