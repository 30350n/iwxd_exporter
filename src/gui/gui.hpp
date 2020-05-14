#pragma once

#include "nuklear_gdip.hpp"

namespace gui
{
	class gui
	{
		private:
			HWND window;
			WNDCLASSW wc;

			gdip_context gdip;
			GdipFont* font;

			int running;
			int needs_refresh;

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
			gui() = delete;
			gui(std::wstring name, uint16_t width, uint16_t height)
			{
				this->running = 1;
				this->needs_refresh = 1;

				memset(&this->wc, 0, sizeof(this->wc));
				this->wc.style = CS_DBLCLKS;
				this->wc.lpfnWndProc = gui::gui::WindowProc;
				this->wc.hInstance = GetModuleHandleW(0);
				this->wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
				this->wc.hCursor = LoadCursor(NULL, IDC_ARROW);
				this->wc.lpszClassName = name.c_str();
				RegisterClassW(&this->wc);

				RECT rect = { 0, 0, width, height };
				DWORD style = WS_OVERLAPPEDWINDOW;
				DWORD exstyle = WS_EX_APPWINDOW;
				AdjustWindowRectEx(&rect, style, FALSE, exstyle);

				this->gdip = nk_gdip_init(this->window, width, height);
				this->font = nk_gdipfont_create(L"Arial", 12);
				nk_gdip_set_font(this->gdip, this->font);

				this->window = CreateWindowExW(exstyle, this->wc.lpszClassName, name.c_str(),
					style | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
					rect.right - rect.left, rect.bottom - rect.top,
					NULL, NULL, this->wc.hInstance, &this->gdip);
			}

			void update()
			{
				MSG msg;
				nk_input_begin(&this->gdip.nk_ctx);
				if (needs_refresh == 0) {
					if (GetMessageW(&msg, NULL, 0, 0) <= 0)
						running = 0;
					else {
						TranslateMessage(&msg);
						DispatchMessageW(&msg);
					}
					needs_refresh = 1;
				}
				else needs_refresh = 0;
				while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
					if (msg.message == WM_QUIT)
						running = 0;
					TranslateMessage(&msg);
					DispatchMessageW(&msg);
					needs_refresh = 1;
				}
				nk_input_end(&this->gdip.nk_ctx);

				/* GUI */
				if (nk_begin(&this->gdip.nk_ctx, "Demo", nk_rect(50, 50, 200, 200),
					NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE |
					NK_WINDOW_CLOSABLE | NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE))
				{
					enum { EASY, HARD };
					static int op = EASY;
					static int property = 20;

					nk_layout_row_static(&this->gdip.nk_ctx, 30, 80, 1);
					if (nk_button_label(&this->gdip.nk_ctx, "button"))
						fprintf(stdout, "button pressed\n");
					nk_layout_row_dynamic(&this->gdip.nk_ctx, 30, 2);
					if (nk_option_label(&this->gdip.nk_ctx, "easy", op == EASY)) op = EASY;
					if (nk_option_label(&this->gdip.nk_ctx, "hard", op == HARD)) op = HARD;
					nk_layout_row_dynamic(&this->gdip.nk_ctx, 22, 1);
					nk_property_int(&this->gdip.nk_ctx, "Compression:", 0, &property, 100, 10, 1);
				}
				nk_end(&this->gdip.nk_ctx);
				/* Draw */
				nk_gdip_render(this->gdip, NK_ANTI_ALIASING_ON, nk_rgb(30, 30, 30));
			}

			~gui()
			{
				nk_gdipfont_del(this->font);
				nk_gdip_shutdown(this->gdip);
				UnregisterClassW(this->wc.lpszClassName, this->wc.hInstance);
			}
	};
}
