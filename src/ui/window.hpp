#pragma once

#include "nuklear_gdip.hpp"

namespace window
{
	class window
	{
		private:
			std::wstring name;
			HWND wnd;
			WNDCLASSW wc;

			bool refresh = true;

			static LRESULT CALLBACK WindowProc(HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam)
			{
				static gdip_context* gdip;
				switch (msg)
				{
					case WM_CREATE:
					{
						CREATESTRUCT* pCreate = reinterpret_cast<CREATESTRUCT*>(lparam);
						gdip = reinterpret_cast<gdip_context*>(pCreate->lpCreateParams);
						break;
					}

					case WM_DESTROY:
						PostQuitMessage(0);
						return 0;
				}

				if (nk_gdip_handle_event(*gdip, wnd, msg, wparam, lparam))
				{
					return 0;
				}

				return DefWindowProcW(wnd, msg, wparam, lparam);
			}

		public:
			gdip_context gdip;
			window(std::wstring name, uint16_t width, uint16_t height)
			{
				this->name = name;

				memset(&this->wc, 0, sizeof(this->wc));
				this->wc.style = CS_DBLCLKS;
				this->wc.lpfnWndProc = window::WindowProc;
				this->wc.hInstance = GetModuleHandleW(0);
				this->wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);;
				this->wc.hCursor = LoadCursor(NULL, IDC_ARROW);
				this->wc.lpszClassName = this->name.c_str();
				RegisterClassW(&this->wc);

				RECT rect = { 0, 0, width, height };
				DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
				DWORD exstyle = WS_EX_APPWINDOW;
				AdjustWindowRectEx(&rect, style, FALSE, exstyle);

				this->gdip = nk_gdip_init(this->wnd, width, height);

				this->wnd = CreateWindowExW(exstyle, this->wc.lpszClassName, this->name.c_str(),
					style | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
					rect.right - rect.left, rect.bottom - rect.top,
					NULL, NULL, this->wc.hInstance, &this->gdip);
			}

			~window()
			{
				nk_gdip_shutdown(this->gdip);
				UnregisterClassW(this->wc.lpszClassName, this->wc.hInstance);
			}

			void setIcon(nk_image_t image)
			{
				HICON icon;
				((Gdiplus::Bitmap*)image.handle.ptr)->GetHICON(&icon);
				SendMessage(this->wnd, WM_SETICON, ICON_SMALL, (LPARAM)icon);
				SendMessage(this->wnd, WM_SETICON, ICON_BIG, (LPARAM)icon);
			}

			bool handleInput()
			{
				bool quit = false;
				nk_input_begin(&this->gdip.nk_ctx);
				MSG msg;
				if (!this->refresh)
				{
					if (GetMessageW(&msg, NULL, 0, 0) <= 0)
					{
						quit = true;
					}
					else
					{
						TranslateMessage(&msg);
						DispatchMessageW(&msg);
					}
					this->refresh = true;
				}
				else
				{
					this->refresh = false;
				}

				while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
				{
					if (msg.message == WM_QUIT)
					{
						quit = true;
					}

					TranslateMessage(&msg);
					DispatchMessageW(&msg);
					this->refresh = true;
				}
				nk_input_end(&this->gdip.nk_ctx);

				return !quit;
			}
	};
}
