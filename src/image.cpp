#include "stdafx.hpp"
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
		//{ 0x0E, DXGI_FORMAT_BC5_UNORM },
	};

	void patchNormalmap(std::unique_ptr<DirectX::ScratchImage>& img)
	{
		auto tempImg = std::make_unique<DirectX::ScratchImage>();

		DirectX::TransformImage(*img->GetImage(0, 0, 0),
			[](DirectX::XMVECTOR* outPixels, const DirectX::XMVECTOR* inPixels, size_t width, size_t y)
			{
				for (size_t x = 0; x < width; x++)
				{
					DirectX::XMVECTOR pixel = inPixels[x];
					outPixels[x] = DirectX::XMVectorSet(DirectX::XMVectorGetW(pixel), DirectX::XMVectorGetY(pixel), 1.0f, 1.0f);
				}
			}, *tempImg);

		img.reset(tempImg.release());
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

		if (version != 6)
		{
			printf("iwi version: %d\n", version);
		}

		uint8_t format = util::read<uint8_t>(iwiFile);
		uint8_t flags = util::read<uint8_t>(iwiFile);
		uint16_t width = util::read<uint16_t>(iwiFile);
		uint16_t height = util::read<uint16_t>(iwiFile);
		uint16_t depth = util::read<uint16_t>(iwiFile);

		auto it = iwiFormat_to_ddsFormat.find(format);
		if (it == iwiFormat_to_ddsFormat.end())
		{
			printf("Unknown iwi format: 0x%02X\n", format);
			iwiFile.close();
			return nullptr;
		}

		uint32_t mip1 = util::read<uint32_t>(iwiFile);
		uint32_t mip2 = util::read<uint32_t>(iwiFile);
		uint32_t mip3 = util::read<uint32_t>(iwiFile);
		uint32_t mip4 = util::read<uint32_t>(iwiFile);

		uint32_t dataStart = (mip1 == mip2 || mip1 == mip4) ? (uint32_t)iwiFile.tellg() : mip2;
		uint32_t dataSize = iwiFileSize - dataStart;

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

		DirectX::Image img;
		img.format = it->second;
		img.width = width;
		img.height = height;
		img.pixels = data;
		DirectX::ComputePitch(img.format, img.width, img.height, img.rowPitch, img.slicePitch);

		auto result = std::make_unique<DirectX::ScratchImage>();
		if (DirectX::IsCompressed(img.format))
		{
			DirectX::Decompress(img, DXGI_FORMAT_R8G8B8A8_UNORM, *result);
		}
		else
		{
			DirectX::Convert(img, DXGI_FORMAT_R8G8B8A8_UNORM, DirectX::TEX_FILTER_DEFAULT, DirectX::TEX_THRESHOLD_DEFAULT, *result);
		}

		delete[] img.pixels;

		return result;
	}
}

/*
namespace Image
{
#ifdef X86
	namespace D3D9
	{
		void exportImage(const std::string& filepath, const Codmap::Texture* texture)
		{
			HRESULT hres = D3DXSaveTextureToFileA((filepath + texture->name + IMAGE_FORMAT_STRING).c_str(), D3D9_IMAGE_FORMAT, texture->d3dTexture.d3d9basemap, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to export texture: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));
		}

		inline void patchNormal(D3DCOLOR* pixel)
		{
			((uint8_t*)pixel)[0] = ((uint8_t*)pixel)[3];
			((uint8_t*)pixel)[2] = 0xFF;
			((uint8_t*)pixel)[3] = 0xFF;
		}

		void exportNormalmap(const std::string& filepath, const Codmap::Texture* texture)
		{
			HRESULT hres;

			LPDIRECT3DDEVICE9 d3dDevice;
			texture->d3dTexture.d3d9basemap->GetDevice(&d3dDevice);

			D3DSURFACE_DESC textureDesc;
			texture->d3dTexture.d3d9map->GetLevelDesc(0, &textureDesc);

			D3DLOCKED_RECT lockedSrcRect;
			hres = texture->d3dTexture.d3d9map->LockRect(0, &lockedSrcRect, NULL, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to lock rect: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			RECT srcRect = { 0, 0, (LONG)textureDesc.Width, (LONG)textureDesc.Height };

			LPDIRECT3DSURFACE9 surface;
			hres = d3dDevice->CreateOffscreenPlainSurface(textureDesc.Width, textureDesc.Height, D3DFMT_A8B8G8R8, D3DPOOL_SCRATCH, &surface, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to create surface: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			hres = D3DXLoadSurfaceFromMemory(surface, NULL, NULL, lockedSrcRect.pBits, textureDesc.Format, lockedSrcRect.Pitch, NULL, &srcRect, D3DX_DEFAULT, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to load surface: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			texture->d3dTexture.d3d9map->UnlockRect(0);

			D3DSURFACE_DESC surfaceDesc;
			surface->GetDesc(&surfaceDesc);

			D3DLOCKED_RECT lockedRect;
			surface->LockRect(&lockedRect, NULL, NULL);

			D3DCOLOR* data = (D3DCOLOR*)lockedRect.pBits;

			for (uint32_t y = 0; y < textureDesc.Height; y++)
				for (uint32_t x = 0; x < textureDesc.Width; x++)
					patchNormal(&data[y * (lockedRect.Pitch >> 2) + x]);

			surface->UnlockRect();

			hres = D3DXSaveSurfaceToFileA((filepath + texture->name + IMAGE_FORMAT_STRING).c_str(), D3D9_IMAGE_FORMAT, surface, NULL, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to export texture: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			surface->Release();
		}

		void cubeToEqui(LPDIRECT3DCUBETEXTURE9 src, LPDIRECT3DSURFACE9* dest)
		{
			LPDIRECT3DDEVICE9 d3dDevice;
			src->GetDevice(&d3dDevice);

			D3DSURFACE_DESC srcDesc;
			src->GetLevelDesc(0, &srcDesc);

			D3DSURFACE_DESC destDesc;
			(*dest)->GetDesc(&destDesc);

			RECT srcRect = { 0, 0, (LONG)srcDesc.Width, (LONG)srcDesc.Height };

			LPDIRECT3DSURFACE9 cubeSurfaces[6];
			D3DLOCKED_RECT lockedSrcRect;
			D3DLOCKED_RECT lockedCubeRects[6];

			for (uint32_t i = 0; i < 6; i++)
			{
				d3dDevice->CreateOffscreenPlainSurface(srcDesc.Width, srcDesc.Height, D3DFMT_A8B8G8R8, D3DPOOL_SCRATCH, &cubeSurfaces[i], NULL);

				src->LockRect((D3DCUBEMAP_FACES)i, 0, &lockedSrcRect, NULL, NULL);
				D3DXLoadSurfaceFromMemory(cubeSurfaces[i], NULL, NULL, lockedSrcRect.pBits, srcDesc.Format, lockedSrcRect.Pitch, NULL, &srcRect, D3DX_DEFAULT, NULL);
				src->UnlockRect((D3DCUBEMAP_FACES)i, 0);

				cubeSurfaces[i]->LockRect(&lockedCubeRects[i], NULL, NULL);
			}

			D3DLOCKED_RECT lockedDestRect;
			(*dest)->LockRect(&lockedDestRect, NULL, NULL);

			for (uint32_t y = 0; y < destDesc.Height; y++)
			{
				for (uint32_t x = 0; x < destDesc.Width; x++)
				{
					float normalized[2];
					normalized[0] = 2.0f * (float)x / (float)destDesc.Width - 1.0f;
					normalized[1] = 2.0f * (float)y / (float)destDesc.Height - 1.0f;

					float theta = normalized[0] * PI;
					float phi = normalized[1] * PI * 0.5f;

					float dir[3];
					dir[0] = cos(phi) * sin(theta);
					dir[1] = cos(phi) * cos(theta);
					dir[2] = sin(phi);

					D3DLOCKED_RECT currentRect;

					uint32_t u, v;

					if (abs(dir[0]) > abs(dir[1]) && abs(dir[0]) > abs(dir[2]))
					{
						u = std::clamp((UINT)((1.0f - dir[2] / dir[0]) / 2 * srcDesc.Height), (UINT)0, srcDesc.Height - 1);
						v = std::clamp((UINT)((1.0f + dir[1] / abs(dir[0])) / 2 * srcDesc.Width), (UINT)0, srcDesc.Width - 1);

						currentRect = lockedCubeRects[1 - signbit(dir[0])];
						((D3DCOLOR*)lockedDestRect.pBits)[y * (lockedDestRect.Pitch >> 2) + x] = ((D3DCOLOR*)currentRect.pBits)[v * (currentRect.Pitch >> 2) + u];
					}

					else if (abs(dir[1]) > abs(dir[2]))
					{
						u = std::clamp((UINT)((1.0f - dir[0] / abs(dir[1])) / 2 * srcDesc.Width), (UINT)0, srcDesc.Width - 1);
						v = std::clamp((UINT)((1.0f + dir[2] / dir[1]) / 2 * srcDesc.Height), (UINT)0, srcDesc.Height - 1);

						currentRect = lockedCubeRects[3 - signbit(dir[1])];
						((D3DCOLOR*)lockedDestRect.pBits)[y * (lockedDestRect.Pitch >> 2) + x] = ((D3DCOLOR*)currentRect.pBits)[v * (currentRect.Pitch >> 2) + u];
					}

					else
					{
						uint32_t u = std::clamp((UINT)((1.0f + dir[0] / dir[2]) / 2 * srcDesc.Height), (UINT)0, srcDesc.Height - 1);
						uint32_t v = std::clamp((UINT)((1.0f + dir[1] / abs(dir[2])) / 2 * srcDesc.Width), (UINT)0, srcDesc.Width - 1);

						currentRect = lockedCubeRects[5 - signbit(dir[2])];
						((D3DCOLOR*)lockedDestRect.pBits)[y * (lockedDestRect.Pitch >> 2) + x] = ((D3DCOLOR*)currentRect.pBits)[v * (currentRect.Pitch >> 2) + u];
					}
				}
			}

			for (uint32_t i = 0; i < 6; i++)
			{
				cubeSurfaces[i]->UnlockRect();
				cubeSurfaces[i]->Release();
			}

			(*dest)->UnlockRect();
		}

		void exportCubeMapEqui(const std::string& filepath, const Codmap::Texture* texture)
		{
			HRESULT hres;

			LPDIRECT3DDEVICE9 d3dDevice;
			texture->d3dTexture.d3d9cubemap->GetDevice(&d3dDevice);

			LPDIRECT3DSURFACE9 surface;
			hres = d3dDevice->CreateOffscreenPlainSurface(CUBEMAP_WIDTH, CUBEMAP_HEIGHT, D3DFMT_A8B8G8R8, D3DPOOL_SCRATCH, &surface, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to create surface: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			cubeToEqui(texture->d3dTexture.d3d9cubemap, &surface);

			hres = D3DXSaveSurfaceToFileA((filepath + texture->name + "_equi" + IMAGE_FORMAT_STRING).c_str(), D3D9_IMAGE_FORMAT, surface, NULL, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to export texture: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			surface->Release();
		}

		void exportCubeMap(const std::string& filepath, const Codmap::Texture* texture)
		{
			HRESULT hres;

			LPDIRECT3DDEVICE9 d3dDevice;
			texture->d3dTexture.d3d9cubemap->GetDevice(&d3dDevice);

			D3DSURFACE_DESC cubemapDesc;
			texture->d3dTexture.d3d9cubemap->GetLevelDesc(0, &cubemapDesc);

			uint32_t destPoints[6][4] =
			{
				cubemapDesc.Width,		cubemapDesc.Height,		3, 1,
				cubemapDesc.Width * 3,	cubemapDesc.Height,		1, 1,
				0,						cubemapDesc.Height,		2, 1,
				cubemapDesc.Width * 2,	cubemapDesc.Height,		0, 1,
				cubemapDesc.Width,		0,						3, 1,
				cubemapDesc.Width,		cubemapDesc.Height * 2, 3, 1,
			};

			LPDIRECT3DSURFACE9 surface;
			hres = d3dDevice->CreateOffscreenPlainSurface(cubemapDesc.Width * 4, cubemapDesc.Height * 3, D3DFMT_A8B8G8R8, D3DPOOL_SCRATCH, &surface, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to create surface: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			RECT rect = { 0, 0, (LONG)cubemapDesc.Width, (LONG)cubemapDesc.Height };

			D3DLOCKED_RECT lockedDestRect;
			surface->LockRect(&lockedDestRect, NULL, NULL);

			for (uint32_t i = 0; i < 6; i++)
			{
				LPDIRECT3DSURFACE9 cubeSurface;
				d3dDevice->CreateOffscreenPlainSurface(cubemapDesc.Width, cubemapDesc.Height, D3DFMT_A8B8G8R8, D3DPOOL_SCRATCH, &cubeSurface, NULL);

				D3DLOCKED_RECT lockedCubeRect;
				texture->d3dTexture.d3d9cubemap->LockRect((D3DCUBEMAP_FACES)i, 0, &lockedCubeRect, NULL, NULL);
				D3DXLoadSurfaceFromMemory(cubeSurface, NULL, NULL, lockedCubeRect.pBits, cubemapDesc.Format, lockedCubeRect.Pitch, NULL, &rect, D3DX_DEFAULT, NULL);
				texture->d3dTexture.d3d9cubemap->UnlockRect((D3DCUBEMAP_FACES)i, 0);

				D3DLOCKED_RECT lockedSrcRect;
				cubeSurface->LockRect(&lockedSrcRect, NULL, NULL);

				for (uint32_t y = 0; y < cubemapDesc.Height; y++)
				{
					for (uint32_t x = 0; x < cubemapDesc.Width; x++)
					{
						uint32_t u, v, xm;

						xm = destPoints[i][3] ? cubemapDesc.Width - x - 1 : x;

						switch (destPoints[i][2] % 4)
						{
						case 0:
							u = destPoints[i][0] + xm;
							v = destPoints[i][1] + y;
							break;

						case 1:
							u = destPoints[i][0] + cubemapDesc.Width - y - 1;
							v = destPoints[i][1] + xm;
							break;

						case 2:
							u = destPoints[i][0] + cubemapDesc.Width - xm - 1;
							v = destPoints[i][1] + cubemapDesc.Height - y - 1;
							break;

						case 3:
							u = destPoints[i][0] + y;
							v = destPoints[i][1] + cubemapDesc.Height - xm - 1;
							break;
						}

						((D3DCOLOR*)lockedDestRect.pBits)[v * (lockedDestRect.Pitch >> 2) + u] = ((D3DCOLOR*)lockedSrcRect.pBits)[y * (lockedSrcRect.Pitch >> 2) + x];
					}
				}

				cubeSurface->UnlockRect();
				cubeSurface->Release();
			}

			surface->UnlockRect();

			hres = D3DXSaveSurfaceToFileA((filepath + texture->name + IMAGE_FORMAT_STRING).c_str(), D3D9_IMAGE_FORMAT, surface, NULL, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to export texture: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			surface->Release();
		}
	}
#endif
	namespace D3D11
	{
		void exportImage(const std::string& filepath, const Codmap::Texture* texture)
		{
			ID3D11Device* d3dDevice;
			texture->d3dTexture.d3d11map->GetDevice(&d3dDevice);

			ID3D11DeviceContext* d3dDeviceContext;
			d3dDevice->GetImmediateContext(&d3dDeviceContext);

			HRESULT hres = D3DX11SaveTextureToFileA(d3dDeviceContext, texture->d3dTexture.d3d11map, D3D11_IMAGE_FORMAT, (filepath + texture->name + IMAGE_FORMAT_STRING).c_str());
			if (S_OK != hres)
				fprintf(stderr, "Warning: Failed to export texture: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));
		}

		inline void patchNormal(uint32_t* pixel)
		{
			((uint8_t*)pixel)[0] = (uint8_t)((int)((int8_t*)pixel)[0] + 128);
			((uint8_t*)pixel)[1] = (uint8_t)((int)((int8_t*)pixel)[1] + 128);
			((uint8_t*)pixel)[2] = 0xFF;
			((uint8_t*)pixel)[3] = 0xFF;
		}

		void exportNormalmap(const std::string& filepath, const Codmap::Texture* texture)
		{
			HRESULT hres;

			D3D11_TEXTURE2D_DESC textureDesc;
			texture->d3dTexture.d3d11map->GetDesc(&textureDesc);

			ID3D11Device* d3dDevice;
			texture->d3dTexture.d3d11map->GetDevice(&d3dDevice);

			ID3D11DeviceContext* d3dDeviceContext;
			d3dDevice->GetImmediateContext(&d3dDeviceContext);

			ID3D11Texture2D* normalmap;
			D3D11_TEXTURE2D_DESC normalmapDesc = CD3D11_TEXTURE2D_DESC(DXGI_FORMAT_R8G8B8A8_UNORM, textureDesc.Width, textureDesc.Height, 1, 0, 0, D3D11_USAGE_STAGING, D3D11_CPU_ACCESS_WRITE);

			hres = d3dDevice->CreateTexture2D(&normalmapDesc, NULL, &normalmap);
			if (S_OK != hres)
				fprintf(stderr, "Warning: Failed to create texture: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			D3DX11_TEXTURE_LOAD_INFO loadInfo;
			loadInfo.pSrcBox = NULL;
			loadInfo.pDstBox = NULL;
			loadInfo.SrcFirstMip = 0;
			loadInfo.DstFirstMip = 0;
			loadInfo.NumMips = D3DX11_DEFAULT;
			loadInfo.SrcFirstElement = 0;
			loadInfo.DstFirstElement = 0;
			loadInfo.NumElements = D3DX11_DEFAULT;
			loadInfo.Filter = D3DX11_DEFAULT;
			loadInfo.MipFilter = D3DX11_DEFAULT;

			D3DX11LoadTextureFromTexture(d3dDeviceContext, texture->d3dTexture.d3d11map, &loadInfo, normalmap);

			D3D11_MAPPED_SUBRESOURCE mappedSubresource;
			d3dDeviceContext->Map(normalmap, 0, D3D11_MAP_WRITE, NULL, &mappedSubresource);

			for (uint32_t y = 0; y < textureDesc.Height; y++)
				for (uint32_t x = 0; x < textureDesc.Width; x++)
					patchNormal(&((uint32_t*)mappedSubresource.pData)[y * (mappedSubresource.RowPitch >> 2) + x]);

			d3dDeviceContext->Unmap(normalmap, 0);

			hres = D3DX11SaveTextureToFileA(d3dDeviceContext, normalmap, D3D11_IMAGE_FORMAT, (filepath + texture->name + IMAGE_FORMAT_STRING).c_str());
			if (S_OK != hres)
				fprintf(stderr, "Warning: Failed to export texture: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			normalmap->Release();
			d3dDeviceContext->Release();
		}

		/*void cubeToEqui(ID3D11Texture2D* src, ID3D11Texture2D** dest)
		{
			ID3D11Device* d3dDevice;
			src->GetDevice(&d3dDevice);

			D3DSURFACE_DESC srcDesc;
			src->GetLevelDesc(0, &srcDesc);

			D3DSURFACE_DESC destDesc;
			(*dest)->GetDesc(&destDesc);

			RECT srcRect = { 0, 0, (LONG)srcDesc.Width, (LONG)srcDesc.Height };

			LPDIRECT3DSURFACE9 cubeSurfaces[6];
			D3DLOCKED_RECT lockedSrcRect;
			D3DLOCKED_RECT lockedCubeRects[6];

			for (uint32_t i = 0; i < 6; i++)
			{
				d3dDevice->CreateOffscreenPlainSurface(srcDesc.Width, srcDesc.Height, D3DFMT_A8B8G8R8, D3DPOOL_SCRATCH, &cubeSurfaces[i], NULL);

				src->LockRect((D3DCUBEMAP_FACES)i, 0, &lockedSrcRect, NULL, NULL);
				D3DXLoadSurfaceFromMemory(cubeSurfaces[i], NULL, NULL, lockedSrcRect.pBits, srcDesc.Format, lockedSrcRect.Pitch, NULL, &srcRect, D3DX_DEFAULT, NULL);
				src->UnlockRect((D3DCUBEMAP_FACES)i, 0);

				cubeSurfaces[i]->LockRect(&lockedCubeRects[i], NULL, NULL);
			}

			D3DLOCKED_RECT lockedDestRect;
			(*dest)->LockRect(&lockedDestRect, NULL, NULL);

			for (uint32_t y = 0; y < destDesc.Height; y++)
			{
				for (uint32_t x = 0; x < destDesc.Width; x++)
				{
					float normalized[2];
					normalized[0] = 2.0f * (float)x / (float)destDesc.Width - 1.0f;
					normalized[1] = 2.0f * (float)y / (float)destDesc.Height - 1.0f;

					float theta = normalized[0] * PI;
					float phi = normalized[1] * PI * 0.5f;

					float dir[3];
					dir[0] = cos(phi) * sin(theta);
					dir[1] = cos(phi) * cos(theta);
					dir[2] = sin(phi);

					D3DLOCKED_RECT currentRect;

					uint32_t u, v;

					if (abs(dir[0]) > abs(dir[1]) && abs(dir[0]) > abs(dir[2]))
					{
						u = std::clamp((UINT)((1.0f - dir[2] / dir[0]) / 2 * srcDesc.Height), (UINT)0, srcDesc.Height - 1);
						v = std::clamp((UINT)((1.0f + dir[1] / abs(dir[0])) / 2 * srcDesc.Width), (UINT)0, srcDesc.Width - 1);

						currentRect = lockedCubeRects[1 - signbit(dir[0])];
						((D3DCOLOR*)lockedDestRect.pBits)[y * (lockedDestRect.Pitch >> 2) + x] = ((D3DCOLOR*)currentRect.pBits)[v * (currentRect.Pitch >> 2) + u];
					}

					else if (abs(dir[1]) > abs(dir[2]))
					{
						u = std::clamp((UINT)((1.0f - dir[0] / abs(dir[1])) / 2 * srcDesc.Width), (UINT)0, srcDesc.Width - 1);
						v = std::clamp((UINT)((1.0f + dir[2] / dir[1]) / 2 * srcDesc.Height), (UINT)0, srcDesc.Height - 1);

						currentRect = lockedCubeRects[3 - signbit(dir[1])];
						((D3DCOLOR*)lockedDestRect.pBits)[y * (lockedDestRect.Pitch >> 2) + x] = ((D3DCOLOR*)currentRect.pBits)[v * (currentRect.Pitch >> 2) + u];
					}

					else
					{
						uint32_t u = std::clamp((UINT)((1.0f + dir[0] / dir[2]) / 2 * srcDesc.Height), (UINT)0, srcDesc.Height - 1);
						uint32_t v = std::clamp((UINT)((1.0f + dir[1] / abs(dir[2])) / 2 * srcDesc.Width), (UINT)0, srcDesc.Width - 1);

						currentRect = lockedCubeRects[5 - signbit(dir[2])];
						((D3DCOLOR*)lockedDestRect.pBits)[y * (lockedDestRect.Pitch >> 2) + x] = ((D3DCOLOR*)currentRect.pBits)[v * (currentRect.Pitch >> 2) + u];
					}
				}
			}

			for (uint32_t i = 0; i < 6; i++)
			{
				cubeSurfaces[i]->UnlockRect();
				cubeSurfaces[i]->Release();
			}

			(*dest)->UnlockRect();
		}

		void exportCubeMapEqui(const std::string& filepath, const Codmap::Texture* texture)
		{
			HRESULT hres;

			LPDIRECT3DDEVICE9 d3dDevice;
			texture->d3dTexture.cubemap->GetDevice(&d3dDevice);

			LPDIRECT3DSURFACE9 surface;
			hres = d3dDevice->CreateOffscreenPlainSurface(CUBEMAP_WIDTH, CUBEMAP_HEIGHT, D3DFMT_A8B8G8R8, D3DPOOL_SCRATCH, &surface, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to create surface: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			cubeToEqui(texture->d3dTexture.cubemap, &surface);

			hres = D3DXSaveSurfaceToFileA((filepath + texture->name + "_equi" + IMAGE_FORMAT_STRING).c_str(), IMAGE_FORMAT, surface, NULL, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to export texture: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			surface->Release();
		}

		void exportCubeMap(const std::string& filepath, const Codmap::Texture* texture)
		{
			HRESULT hres;

			ID3D11Device* d3dDevice;
			texture->d3dTexture.map->GetDevice(&d3dDevice);

			ID3D11DeviceContext* d3dDeviceContext;
			d3dDevice->GetImmediateContext(&d3dDeviceContext);

			D3D11_TEXTURE2D_DESC texureDesc;
			texture->d3dTexture.map->GetDesc(&texureDesc);

			uint32_t destPoints[6][4] =
			{
				texureDesc.Width,		texureDesc.Height,		3, 1,
				texureDesc.Width * 3,	texureDesc.Height,		1, 1,
				0,						texureDesc.Height,		2, 1,
				texureDesc.Width * 2,	texureDesc.Height,		0, 1,
				texureDesc.Width,		0,						3, 1,
				texureDesc.Width,		texureDesc.Height * 2, 3, 1,
			};

			ID3D11Texture2D* cubemap;
			D3D11_TEXTURE2D_DESC cubemapDesc = CD3D11_TEXTURE2D_DESC(DXGI_FORMAT_R8G8B8A8_UINT, cubemapDesc.Width * 4, cubemapDesc.Height * 3, 1, 0, D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DYNAMIC);
			hres = d3dDevice->CreateTexture2D(&cubemapDesc, NULL, &cubemap);
			if (S_OK != hres)
				fprintf(stderr, "Warning: Failed to create surface: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			RECT rect = { 0, 0, (LONG)cubemapDesc.Width, (LONG)cubemapDesc.Height };

			D3D11_MAPPED_SUBRESOURCE mappedSubresource;
			d3dDeviceContext->Map(cubemap, 0, D3D11_MAP_WRITE, NULL, &mappedSubresource);

			for (uint32_t i = 0; i < 6; i++)
			{
				ID3D11Texture2D* cubemapSide;
				D3D11_TEXTURE2D_DESC cubemapSideDesc = CD3D11_TEXTURE2D_DESC(DXGI_FORMAT_R8G8B8A8_UINT, cubemapDesc.Width, cubemapDesc.Height, 1, 0, D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DYNAMIC);
				hres = d3dDevice->CreateTexture2D(&cubemapSideDesc, NULL, &cubemapSide);
				d3dDevice->CreateOffscreenPlainSurface(cubemapDesc.Width, cubemapDesc.Height, D3DFMT_A8B8G8R8, D3DPOOL_SCRATCH, &cubeSurface, NULL);

				D3DX11LoadTextureFromTexture()

				D3DLOCKED_RECT lockedCubeRect;
				texture->d3dTexture.cubemap->LockRect((D3DCUBEMAP_FACES)i, 0, &lockedCubeRect, NULL, NULL);
				D3DXLoadSurfaceFromMemory(cubeSurface, NULL, NULL, lockedCubeRect.pBits, cubemapDesc.Format, lockedCubeRect.Pitch, NULL, &rect, D3DX_DEFAULT, NULL);
				texture->d3dTexture.cubemap->UnlockRect((D3DCUBEMAP_FACES)i, 0);

				D3DLOCKED_RECT lockedSrcRect;
				cubeSurface->LockRect(&lockedSrcRect, NULL, NULL);

				for (uint32_t y = 0; y < cubemapDesc.Height; y++)
				{
					for (uint32_t x = 0; x < cubemapDesc.Width; x++)
					{
						uint32_t u, v, xm;

						xm = destPoints[i][3] ? cubemapDesc.Width - x - 1 : x;

						switch (destPoints[i][2] % 4)
						{
						case 0:
							u = destPoints[i][0] + xm;
							v = destPoints[i][1] + y;
							break;

						case 1:
							u = destPoints[i][0] + cubemapDesc.Width - y - 1;
							v = destPoints[i][1] + xm;
							break;

						case 2:
							u = destPoints[i][0] + cubemapDesc.Width - xm - 1;
							v = destPoints[i][1] + cubemapDesc.Height - y - 1;
							break;

						case 3:
							u = destPoints[i][0] + y;
							v = destPoints[i][1] + cubemapDesc.Height - xm - 1;
							break;
						}

						((D3DCOLOR*)lockedDestRect.pBits)[v * (lockedDestRect.Pitch >> 2) + u] = ((D3DCOLOR*)lockedSrcRect.pBits)[y * (lockedSrcRect.Pitch >> 2) + x];
					}
				}

				cubeSurface->UnlockRect();
				cubeSurface->Release();
			}

			surface->UnlockRect();

			hres = D3DXSaveSurfaceToFileA((filepath + texture->name + IMAGE_FORMAT_STRING).c_str(), IMAGE_FORMAT, surface, NULL, NULL);
			if (D3D_OK != hres)
				fprintf(stderr, "Warning: Failed to export texture: \"%s%s\"\nD3DXError: %s, Description: %s\n", texture->name.c_str(), IMAGE_FORMAT_STRING, DXGetErrorString(hres), DXGetErrorDescription(hres));

			surface->Release();
		}*
	}
}
*/