#pragma once

namespace gui
{
	class gui
	{
		private:
			HWND window;
			WNDCLASSW wc;

			gdip_context gdip;
			GdipFont* font;

			static LRESULT CALLBACK WindowProc(HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam);

		public:
			gui(std::wstring name, uint16_t width, uint16_t height);

			~gui();
	};
}
