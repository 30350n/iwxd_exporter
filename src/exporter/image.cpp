#include <stdafx.hpp>
#include "image.hpp"

namespace image
{
	std::map<uint8_t, DXGI_FORMAT> iwiFormat_to_ddsFormat =
	{
		//{ 0x01, DXGI_FORMAT_R8G8B8A8_UNORM },
		{ 0x02, DXGI_FORMAT_B8G8R8A8_UNORM },
		//{ 0x03, DXGI_FORMAT_D16_UNORM },
		//{ 0x04, DXGI_FORMAT_A8_UNORM },
		//{ 0x05, DXGI_FORMAT_A8_UNORM },
		{ 0x0B, DXGI_FORMAT_BC1_UNORM },
		{ 0x0C, DXGI_FORMAT_BC2_UNORM },
		{ 0x0D, DXGI_FORMAT_BC3_UNORM },
		{ 0x0E, DXGI_FORMAT_BC5_UNORM },
	};

	void patchNormalmap_A(std::unique_ptr<DirectX::ScratchImage>& img)
	{
		auto newImg = std::make_unique<DirectX::ScratchImage>();

		DirectX::TransformImage(*img->GetImage(0, 0, 0),
			[](DirectX::XMVECTOR* outPixels, const DirectX::XMVECTOR* inPixels, size_t width, size_t y)
			{
				for (size_t x = 0; x < width; x++)
				{
					DirectX::XMVECTOR pixel = inPixels[x];
					outPixels[x] = DirectX::XMVectorSet(DirectX::XMVectorGetW(pixel), DirectX::XMVectorGetY(pixel), 1.0f, 1.0f);
				}
			}, *newImg);

		img = std::move(newImg);
	}

	void patchNormalmap_B(std::unique_ptr<DirectX::ScratchImage>& img)
	{
		auto newImg = std::make_unique<DirectX::ScratchImage>();

		DirectX::TransformImage(*img->GetImage(0, 0, 0),
			[](DirectX::XMVECTOR* outPixels, const DirectX::XMVECTOR* inPixels, size_t width, size_t y)
			{
				for (size_t x = 0; x < width; x++)
				{
					DirectX::XMVECTOR pixel = inPixels[x];
					float r = 2.0f * DirectX::XMVectorGetX(pixel) - 1.0f;
					float g = 2.0f * DirectX::XMVectorGetY(pixel) - 1.0f;
					float bSq = 1.0f - (std::powf(r, 2) + std::powf(g, 2));
					float b = (bSq > 0) ? std::min((sqrtf(bSq) + 1.0f) * 0.5f, 1.0f) : 0.5f;
					pixel = DirectX::XMVectorSetZ(pixel, b);
					outPixels[x] = pixel;
				}
			}, *newImg);

		img = std::move(newImg);
	}

	void patchCubemap(std::unique_ptr<DirectX::ScratchImage>& img)
	{
		if (img->GetImageCount() != 6)
		{
#ifdef _DEBUG
			printf("Failed to patch cubemap: imageCount %d != 6\n", img->GetImageCount());
#endif
			return;
		}

		size_t width = img->GetMetadata().width;
		size_t height = img->GetMetadata().height;

		size_t newWidth = width * 4;
		size_t newHeight = height * 2;

		auto result = std::make_unique<DirectX::ScratchImage>();
		result->Initialize2D(DXGI_FORMAT_R8G8B8A8_UNORM, newWidth, newHeight, 1, 1);
		size_t destRowPitch = result->GetImage(0, 0, 0)->rowPitch;
		auto destPixels = result->GetPixels();

		for (size_t y = 0; y < newHeight; y++)
		{
			for (size_t x = 0; x < newWidth; x++)
			{
				Vector2 normalized;
				normalized[0] = 2.0f * (float)x / (float)newWidth - 1.0f;
				normalized[1] = 2.0f * (float)y / (float)newHeight - 1.0f;

				float theta = normalized[0] * PI;
				float phi = normalized[1] * PI * 0.5f;

				Vector3 dir;
				dir[0] = cos(phi) * sin(theta);
				dir[1] = cos(phi) * cos(theta);
				dir[2] = sin(phi);

				size_t u, v;
				const DirectX::Image* currentImage;
				if (abs(dir[0]) > abs(dir[1]) && abs(dir[0]) > abs(dir[2]))
				{
					u = std::clamp((size_t)((1.0f - dir[2] / dir[0]) / 2 * height), (size_t)0, height - 1);
					v = std::clamp((size_t)((1.0f + dir[1] / abs(dir[0])) / 2 * width), (size_t)0, width - 1);
					currentImage = &img->GetImages()[1 - signbit(dir[0])];
				}
				else if (abs(dir[1]) > abs(dir[2]))
				{
					u = std::clamp((size_t)((1.0f - dir[0] / abs(dir[1])) / 2 * width), (size_t)0, width - 1);
					v = std::clamp((size_t)((1.0f + dir[2] / dir[1]) / 2 * height), (size_t)0, height - 1);
					currentImage = &img->GetImages()[3 - signbit(dir[1])];
				}
				else
				{
					u = std::clamp((size_t)((1.0f + dir[0] / dir[2]) / 2 * height), (size_t)0, height - 1);
					v = std::clamp((size_t)((1.0f + dir[1] / abs(dir[2])) / 2 * width), (size_t)0, width - 1);
					currentImage = &img->GetImages()[5 - signbit(dir[2])];
				}

				auto destPixel = &destPixels[y * destRowPitch + x * 4];
				auto srcPixel = &currentImage->pixels[v * currentImage->rowPitch + u * 4];
				memcpy_s(destPixel, 4, srcPixel, 4);
			}
		}

		img = std::move(result);
	}

	std::unique_ptr<DirectX::ScratchImage> load_iwi(const std::filesystem::path& iwiPath)
	{
		std::ifstream iwiFile(iwiPath, std::ios::binary);

		iwiFile.seekg(0, iwiFile.end);
		uint32_t iwiFileSize = (uint32_t)iwiFile.tellg();
		iwiFile.seekg(0, iwiFile.beg);

		char magic[3];
		iwiFile.read(magic, 3);
		uint8_t version = util::read<uint8_t>(iwiFile);

		uint8_t format = util::read<uint8_t>(iwiFile);
		uint8_t flags = util::read<uint8_t>(iwiFile);
		uint16_t width = util::read<uint16_t>(iwiFile);
		uint16_t height = util::read<uint16_t>(iwiFile);
		uint16_t depth = util::read<uint16_t>(iwiFile);

		auto it = iwiFormat_to_ddsFormat.find(format);
		if (it == iwiFormat_to_ddsFormat.end())
		{
#ifdef _DEBUG
			printf("Unknown iwi format: 0x%02X\n", format);
#endif
			iwiFile.close();
			return nullptr;
		}

		uint32_t mips[8];
		uint32_t dataStart;
		uint32_t dataSize;

		iwiFile.seekg(0x10);
		switch (version)
		{
			case 0x6:
				iwiFile.seekg(0xC);
			case 0x8:
				iwiFile.read((char*)mips, sizeof(uint32_t) * 4);
				dataStart = (mips[0] == mips[1] || mips[0] == mips[3]) ? (uint32_t)iwiFile.tellg() : mips[1];
				dataSize = iwiFileSize - dataStart;
				break;

			case 0x1B:
				iwiFile.seekg(0x20);
			case 0x0D:
				iwiFile.read((char*)mips, sizeof(uint32_t) * 8);
				dataStart = (mips[0] == mips[1] || mips[0] == mips[7]) ? (uint32_t)iwiFile.tellg() : mips[1];
				dataSize = iwiFileSize - dataStart;
				break;

			default:
#ifdef _DEBUG
				printf("Unknown iwi version: 0x%02X\n", version);
#endif
				iwiFile.close();
				return nullptr;
		}

		uint8_t* data = new uint8_t[dataSize];
		iwiFile.seekg(dataStart);
		iwiFile.read((char*)data, dataSize);

		iwiFile.close();

		if (format == 0x2) // DirectXTex doesn't support 24bit pixel formats
		{
			uint8_t* newData = new uint8_t[dataSize / 3 * 4];

			for (size_t i = 0; i < dataSize / 3; i++)
			{
				newData[i * 4 + 0] = data[i * 3 + 0];
				newData[i * 4 + 1] = data[i * 3 + 1];
				newData[i * 4 + 2] = data[i * 3 + 2];
				newData[i * 4 + 3] = 255;
			}

			delete[] data;
			data = newData;
		}

		DirectX::TexMetadata metadata;
		metadata.format = it->second;
		metadata.width = width;
		metadata.height = height;
		metadata.depth = depth;
		metadata.dimension = DirectX::TEX_DIMENSION_TEXTURE2D;
		metadata.mipLevels = 1;
		metadata.miscFlags2 = 0;
		if (flags & 0x4) // 0x4 = isCubemap
		{
			metadata.arraySize = 6;
			metadata.miscFlags = DirectX::TEX_MISC_TEXTURECUBE;
		}
		else
		{
			metadata.arraySize = 1;
			metadata.miscFlags = 0;
		}

		DirectX::Image images[6];
		for (size_t i = 0; i < metadata.arraySize; i++)
		{
			auto& img = images[i];
			img.format = metadata.format;
			img.width = metadata.width;
			img.height = metadata.height;
			DirectX::ComputePitch(img.format, img.width, img.height, img.rowPitch, img.slicePitch);
			
			img.pixels = data + (dataSize * i / 6);
		}

		auto result = std::make_unique<DirectX::ScratchImage>();
		if (DirectX::IsCompressed(metadata.format))
		{
			DirectX::Decompress(images, metadata.arraySize, metadata, DXGI_FORMAT_R8G8B8A8_UNORM, *result);
		}
		else
		{
			DirectX::Convert(images, metadata.arraySize, metadata, DXGI_FORMAT_R8G8B8A8_UNORM, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, *result);
		}

		delete[] data;

		return result;
	}
}
