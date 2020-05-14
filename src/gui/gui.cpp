#include "gui.hpp"

#include "nuklear_gdip.hpp"

namespace gui
{
	LRESULT CALLBACK gui::WindowProc(HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam)
	{
		switch (msg)
		{
		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;
		}

		gui* window = (gui*)GetWindowLongPtr(wnd, 0);
		if (nk_gdip_handle_event(window->gdip, wnd, msg, wparam, lparam))
		{
			return 0;
		}

		return DefWindowProcW(wnd, msg, wparam, lparam);
	}

	gui::gui(std::wstring name, uint16_t width, uint16_t height)
	{
		int running = 1;
		int needs_refresh = 1;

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

		this->window = CreateWindowExW(exstyle, this->wc.lpszClassName, name.c_str(),
			style | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
			rect.right - rect.left, rect.bottom - rect.top,
			NULL, NULL, this->wc.hInstance, NULL);

		this->gdip = nk_gdip_init(this->window, width, height);
		this->font = nk_gdipfont_create(L"Arial", 12);
		nk_gdip_set_font(this->gdip, this->font);

		SetWindowLongPtr(this->window, 0, (LONG)this);
	}

	gui::~gui()
	{
		nk_gdipfont_del(this->font);
		nk_gdip_shutdown(this->gdip);
		UnregisterClassW(this->wc.lpszClassName, this->wc.hInstance);
	}
}

/*#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

#include "gui.hpp"

static LRESULT CALLBACK WindowProc(HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (msg) {
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}
	if (nk_gdip_handle_event(wnd, msg, wparam, lparam))
		return 0;
	return DefWindowProcW(wnd, msg, wparam, lparam);
}

int createWindow(wchar_t* name, uint16_t width, uint16_t height, HWND window, WNDCLASSW wc)
{
	int running = 1;
	int needs_refresh = 1;

	memset(&wc, 0, sizeof(wc));
	wc.style = CS_DBLCLKS;
	wc.lpfnWndProc = WindowProc;
	wc.hInstance = GetModuleHandleW(0);
	wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.lpszClassName = name;
	RegisterClassW(&wc);

	RECT rect = { 0, 0, width, height };
	DWORD style = WS_OVERLAPPEDWINDOW;
	DWORD exstyle = WS_EX_APPWINDOW;
	AdjustWindowRectEx(&rect, style, FALSE, exstyle);

	window = CreateWindowExW(exstyle, wc.lpszClassName, name,
		style | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
		rect.right - rect.left, rect.bottom - rect.top,
		NULL, NULL, wc.hInstance, NULL);

	return 0;
}

int releaseWindow(WNDCLASSW wc)
{
	UnregisterClassW(wc.lpszClassName, wc.hInstance);

	return 0;
}

int initNuklear(HWND wnd, GdipFont* font)
{
	nk_context_t* ctx = nk_gdip_init(wnd, WINDOW_WIDTH, WINDOW_HEIGHT);
	font = nk_gdipfont_create("Arial", 12);
	nk_gdip_set_font(font);

	return 0;
}

int releaseNuklear(GdipFont* font)
{
	nk_gdipfont_del(font);
	nk_gdip_shutdown();

	return 0;
}

int updateGui(nk_context_t* ctx)
{
	nk_input_begin(ctx);

	MSG msg;
	/*if (GetMessageW(&msg, NULL, 0, 0) <= 0)
	{
		return 1;
	}
	else
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}//

	while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
	{
		if (msg.message == WM_QUIT)
		{
			return 1;
		}

		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
	nk_input_end(ctx);

	// GUI
	if (nk_begin(ctx, "Demo", nk_rect(50, 50, 200, 200),
		NK_WINDOW_BORDER | NK_WINDOW_MOVABLE | NK_WINDOW_SCALABLE |
		NK_WINDOW_CLOSABLE | NK_WINDOW_MINIMIZABLE | NK_WINDOW_TITLE))
	{
		enum { EASY, HARD };
		static int op = EASY;
		static int property = 20;

		nk_layout_row_static(ctx, 30, 80, 1);
		if (nk_button_label(ctx, "button"))
			fprintf(stdout, "button pressed\n");
		nk_layout_row_dynamic(ctx, 30, 2);
		if (nk_option_label(ctx, "easy", op == EASY)) op = EASY;
		if (nk_option_label(ctx, "hard", op == HARD)) op = HARD;
		nk_layout_row_dynamic(ctx, 22, 1);
		nk_property_int(ctx, "Compression:", 0, &property, 100, 10, 1);
	}
	nk_end(ctx);

	// Draw
	nk_gdip_render(NK_ANTI_ALIASING_ON, nk_rgb(30, 30, 30));

	return 0;
}*/
