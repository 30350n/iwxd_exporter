#pragma once

#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_BUTTON_TRIGGER_ON_RELEASE
#define NK_IMPLEMENTATION

#include <algorithm>
namespace Gdiplus
{
	using std::min;
	using std::max;
}

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <gdiplusflat.h>
#include <shlwapi.h>
#include <nuklear.h>

#undef min
#undef max

#include <string>

typedef struct nk_color nk_color_t;
typedef struct nk_image nk_image_t;
typedef struct nk_vec2i nk_vec2i_t;
typedef struct nk_text_edit nk_text_edit_t;
typedef struct nk_context nk_context_t;
typedef struct nk_user_font nk_user_font_t;
typedef struct nk_command nk_command_t;

struct GdipFont
{
	nk_user_font_t nk;
	Gdiplus::Font* handle;
};

struct gdip_context
{
	ULONG_PTR token;

	Gdiplus::Graphics* window;
	Gdiplus::Graphics* graphics;
	Gdiplus::Image* bitmap;
	Gdiplus::Pen* pen;
	Gdiplus::SolidBrush* brush;
	Gdiplus::StringFormat* format;
	Gdiplus::PrivateFontCollection* fontCollection[10];
	INT curFontCollection;

	nk_context_t nk_ctx;
};

NK_API GdipFont* nk_gdipfont_create(std::wstring name, Gdiplus::REAL size);
NK_API GdipFont* nk_gdipfont_create_from_file(gdip_context& gdip, std::wstring filename, Gdiplus::REAL size);
NK_API GdipFont* nk_gdipfont_create_from_memory(gdip_context& gdip, const void* membuf, int membufSize, Gdiplus::REAL size);
NK_API void nk_gdipfont_del(GdipFont* font);

NK_API gdip_context nk_gdip_init(HWND hwnd, unsigned int width, unsigned int height);
NK_API void nk_gdip_set_font(gdip_context& gdip, GdipFont* gdipfont);
NK_API int nk_gdip_handle_event(gdip_context& gdip, HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam);
NK_API void nk_gdip_render(gdip_context& gdip, nk_anti_aliasing AA, nk_color_t clear);
NK_API void nk_gdip_shutdown(gdip_context& gdip);

NK_API nk_image_t nk_gdip_load_image_from_file(gdip_context& gdip, std::wstring filename);
NK_API nk_image_t nk_gdip_load_image_from_memory(gdip_context& gdip, const void* membuf, nk_uint membufSize);
NK_API void nk_gdip_image_free(gdip_context& gdip, nk_image_t image);

#define WINGDIPAPI __stdcall
#define GDIPCONST const

static Gdiplus::ARGB convert_color(nk_color_t c)
{
	return (c.a << 24) | (c.r << 16) | (c.g << 8) | c.b;
}

static void nk_gdip_scissor(gdip_context& gdip, INT x, INT y, INT w, INT h)
{
	gdip.graphics->SetClip(Gdiplus::Rect(x, y, w + 1, h + 1), Gdiplus::CombineModeReplace);
}

static void nk_gdip_stroke_line(gdip_context& gdip, INT x0, INT y0, INT x1, INT y1, Gdiplus::REAL line_thickness, nk_color_t color)
{
	gdip.pen->SetColor(convert_color(color));
	gdip.pen->SetWidth(line_thickness);
	gdip.graphics->DrawLine(gdip.pen, x0, y0, x1, y1);
}

static void nk_gdip_stroke_rect(gdip_context& gdip, INT x, INT y, INT w, INT h, INT r, Gdiplus::REAL line_thickness, nk_color_t color)
{
	gdip.pen->SetWidth(line_thickness);
	gdip.pen->SetColor(convert_color(color));
	if (r == 0)
	{
		gdip.graphics->DrawRectangle(gdip.pen, x, y, w, h);
	}
	else
	{
		INT d = 2 * r;
		gdip.graphics->DrawArc(gdip.pen, x, y, d, d, 180, 90);
		gdip.graphics->DrawLine(gdip.pen, x + r - 1, y, x + w - r + 1, y);
		gdip.graphics->DrawArc(gdip.pen, x + w - d, y, d, d, 270, 90);
		gdip.graphics->DrawLine(gdip.pen, x + w, y + r - 1, x + w, y + h - r + 1);
		gdip.graphics->DrawArc(gdip.pen, x + w - d, y + h - d, d, d, 0, 90);
		gdip.graphics->DrawLine(gdip.pen, x, y + r - 1, x, y + h - r + 1);
		gdip.graphics->DrawArc(gdip.pen, x, y + h - d, d, d, 90, 90);
		gdip.graphics->DrawLine(gdip.pen, x + r - 1, y + h, x + w - r + 1, y + h);
	}
}

static void nk_gdip_fill_rect(gdip_context& gdip, INT x, INT y, INT w, INT h, INT r, nk_color_t color)
{
	gdip.brush->SetColor(convert_color(color));
	if (r == 0)
	{
		gdip.graphics->FillRectangle(gdip.brush, x, y, w, h);
	}
	else
	{
		// FIXED
		INT d = 2 * r;
		gdip.graphics->FillRectangle(gdip.brush, x + r, y, w - d, h);
		gdip.graphics->FillRectangle(gdip.brush, x, y + r, r + 1, h - d);
		gdip.graphics->FillRectangle(gdip.brush, x + w - r - 1, y + r, r + 1, h - d);
		gdip.graphics->FillEllipse(gdip.brush, x, y, d, d);
		gdip.graphics->FillEllipse(gdip.brush, x + w - d, y, d, d);
		gdip.graphics->FillEllipse(gdip.brush, x + w - d, y + h - d, d, d);
		gdip.graphics->FillEllipse(gdip.brush, x, y + h - d, d, d);

		/*INT d = 2 * r;
		gdip.graphics->FillRectangle(gdip.brush, x + r, y, w - d, h);
		gdip.graphics->FillRectangle(gdip.brush, x, y + r, r, h - d);
		gdip.graphics->FillRectangle(gdip.brush, x + w - r, y + r, r, h - d);
		gdip.graphics->FillPie(gdip.brush, x, y, d, d, 180, 90);
		gdip.graphics->FillPie(gdip.brush, x + w - d, y, d, d, 270, 90);
		gdip.graphics->FillPie(gdip.brush, x + w - d, y + h - d, d, d, 0, 90);
		gdip.graphics->FillPie(gdip.brush, x, y + h - d, d, d, 90, 90);*/
	}
}

static void nk_gdip_fill_triangle(gdip_context& gdip, INT x0, INT y0, INT x1, INT y1, INT x2, INT y2, nk_color_t color)
{
	Gdiplus::Point points[] =
	{
		{ x0, y0 },
		{ x1, y1 },
		{ x2, y2 },
	};

	gdip.brush->SetColor(convert_color(color));
	gdip.graphics->FillPolygon(gdip.brush, points, 3, Gdiplus::FillModeAlternate);
}

static void nk_gdip_stroke_triangle(gdip_context& gdip, INT x0, INT y0, INT x1, INT y1, INT x2, INT y2, Gdiplus::REAL line_thickness, nk_color_t color)
{
	Gdiplus::Point points[] =
	{
		{ x0, y0 },
		{ x1, y1 },
		{ x2, y2 },
		{ x0, y0 },
	};

	gdip.pen->SetWidth(line_thickness);
	gdip.pen->SetColor(convert_color(color));
	gdip.graphics->DrawPolygon(gdip.pen, points, 4);
}

static void nk_gdip_fill_polygon(gdip_context& gdip, const nk_vec2i_t* points, INT count, nk_color_t color)
{
	gdip.brush->SetColor(convert_color(color));
	Gdiplus::Point* gdipPoints = new Gdiplus::Point[count];
	for (INT i = 0; i < count; ++i)
	{
		gdipPoints[i].X = points[i].x;
		gdipPoints[i].Y = points[i].y;
	}
	gdip.graphics->FillPolygon(gdip.brush, gdipPoints, count, Gdiplus::FillModeAlternate);
}

static void nk_gdip_stroke_polygon(gdip_context& gdip, const nk_vec2i_t* points, INT count, Gdiplus::REAL line_thickness, nk_color_t color)
{
	gdip.pen->SetWidth(line_thickness);
	gdip.pen->SetColor(convert_color(color));

	if (count > 0)
	{
		for (INT i = 1; i < count; ++i)
		{
			gdip.graphics->DrawLine(gdip.pen, points[i - 1].x, points[i - 1].y, points[i].x, points[i].y);
		}

		gdip.graphics->DrawLine(gdip.pen, points[count - 1].x, points[count - 1].y, points[0].x, points[0].y);
	}
}

static void nk_gdip_stroke_polyline(gdip_context& gdip, const nk_vec2i_t* points, INT count, Gdiplus::REAL line_thickness, nk_color_t color)
{
	gdip.pen->SetWidth(line_thickness);
	gdip.pen->SetColor(convert_color(color));

	if (count > 0)
	{
		for (INT i = 1; i < count; ++i)
		{
			gdip.graphics->DrawLine(gdip.pen, points[i - 1].x, points[i - 1].y, points[i].x, points[i].y);
		}
	}
}

static void nk_gdip_fill_circle(gdip_context& gdip, INT x, INT y, INT w, INT h, nk_color_t color)
{
	gdip.brush->SetColor(convert_color(color));
	gdip.graphics->FillEllipse(gdip.brush, x, y, w, h);
}

static void nk_gdip_stroke_circle(gdip_context& gdip, INT x, INT y, INT w, INT h, Gdiplus::REAL line_thickness, nk_color_t color)
{
	gdip.pen->SetWidth(line_thickness);
	gdip.pen->SetColor(convert_color(color));
	gdip.graphics->DrawEllipse(gdip.pen, x, y, w, h);
}

static void nk_gdip_stroke_curve(gdip_context& gdip, nk_vec2i_t p1, nk_vec2i_t p2, nk_vec2i_t p3, nk_vec2i_t p4, Gdiplus::REAL line_thickness, nk_color_t color)
{
	gdip.pen->SetWidth(line_thickness);
	gdip.pen->SetColor(convert_color(color));
	gdip.graphics->DrawBezier(gdip.pen, p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, p4.x, p4.y);
}

static void nk_gdip_draw_text(gdip_context& gdip, INT x, INT y, INT w, INT h, std::wstring text, GdipFont* font, nk_color_t color)
{
	Gdiplus::RectF layout = { (FLOAT)x, (FLOAT)y, (FLOAT)w, (FLOAT)h };

	if (text.empty() || !font)
	{
		return;
	}

	gdip.brush->SetColor(convert_color(color));
	gdip.graphics->DrawString(text.c_str(), -1, font->handle, layout, gdip.format, gdip.brush);
}

static void nk_gdip_draw_image(gdip_context& gdip, short x, short y, unsigned short w, unsigned short h, nk_image_t image)
{
	gdip.graphics->DrawImage((Gdiplus::Image*)image.handle.ptr, x, y, w, h);
}

static void nk_gdip_clear(gdip_context& gdip, nk_color_t col)
{
	gdip.graphics->Clear(convert_color(col));
}

static void nk_gdip_blit(gdip_context& gdip, Gdiplus::Graphics* graphics)
{
	graphics->DrawImage(gdip.bitmap, 0, 0);
}

static nk_image_t nk_gdip_image_to_nk(gdip_context& gdip, Gdiplus::Image* image)
{
	nk_image_t img = nk_image_ptr((void*)image);
	img.h = image->GetHeight();
	img.w = image->GetWidth();
	return img;
}

NK_API nk_image_t nk_gdip_load_image_from_file(gdip_context& gdip, std::wstring filename)
{
	Gdiplus::Image* image = Gdiplus::Image::FromFile(filename.c_str());
	if (!image)
	{
		return nk_image_id(0);
	}
	return nk_gdip_image_to_nk(gdip, image);
}

NK_API nk_image_t nk_gdip_load_image_from_memory(gdip_context& gdip, const void* membuf, nk_uint membufSize)
{
	IStream* stream = SHCreateMemStream((const BYTE*)membuf, membufSize);
	if (!stream)
	{
		return nk_image_id(0);
	}

	Gdiplus::Image* image = Gdiplus::Image::FromStream(stream);
	stream->Release();

	if (!image)
	{
		return nk_image_id(0);
	}

	return nk_gdip_image_to_nk(gdip, image);
}

NK_API void nk_gdip_image_free(gdip_context& gdip, nk_image_t image)
{
	if (!image.handle.ptr)
	{
		return;
	}
	delete ((Gdiplus::Image*)image.handle.ptr);
}

NK_API GdipFont* nk_gdipfont_create(std::wstring name, Gdiplus::REAL size)
{
	GdipFont* font = new GdipFont();
	Gdiplus::FontFamily* family = new Gdiplus::FontFamily(name.c_str());
	font->handle = new Gdiplus::Font(family, size, (INT)Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
	delete family;

	return font;
}

Gdiplus::PrivateFontCollection* nk_gdip_getCurFontCollection(gdip_context& gdip)
{
	return gdip.fontCollection[gdip.curFontCollection];
}

NK_API GdipFont* nk_gdipfont_create_from_collection(gdip_context& gdip, Gdiplus::REAL size)
{
	GdipFont* font = new GdipFont();
	Gdiplus::PrivateFontCollection* fontCollection = nk_gdip_getCurFontCollection(gdip);
	
	INT count = fontCollection->GetFamilyCount();
	if (count == 0)
	{
		return nullptr;
	}

	Gdiplus::FontFamily* families = new Gdiplus::FontFamily[count];
	if (!families)
	{
		return nullptr;
	}

	if (fontCollection->GetFamilies(count, families, &count))
	{
		return nullptr;
	}

	if (count < 1)
	{
		return nullptr;
	}

	if (!(font->handle = new Gdiplus::Font(&families[count - 1], size, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel)))
	{
		return nullptr;
	}

	delete[] families;

	gdip.curFontCollection++;
	return font;
}

NK_API GdipFont* nk_gdipfont_create_from_memory(gdip_context& gdip, const void* membuf, int membufSize, Gdiplus::REAL size)
{
	if (!nk_gdip_getCurFontCollection(gdip))
	{
		if (!(gdip.fontCollection[gdip.curFontCollection] = new Gdiplus::PrivateFontCollection))
		{
			return nullptr;
		}
	}

	Gdiplus::PrivateFontCollection* privateFontCollection = nk_gdip_getCurFontCollection(gdip);
	if (privateFontCollection->AddMemoryFont(membuf, membufSize))
	{
		return nullptr;
	}

	return nk_gdipfont_create_from_collection(gdip, size);
}

NK_API GdipFont* nk_gdipfont_create_from_file(gdip_context& gdip, std::wstring filename, Gdiplus::REAL size)
{
	if (!nk_gdip_getCurFontCollection(gdip))
	{
		if (!(gdip.fontCollection[gdip.curFontCollection] = new Gdiplus::PrivateFontCollection))
		{
			return nullptr;
		}
	}

	Gdiplus::PrivateFontCollection* privateFontCollection = nk_gdip_getCurFontCollection(gdip);
	if (privateFontCollection->AddFontFile(filename.c_str()))
	{
		return nullptr;
	}

	return nk_gdipfont_create_from_collection(gdip, size);
}

static Gdiplus::Graphics* nk_gdipfont_get_text_width_gdip_graphics;
static float nk_gdipfont_get_text_width(nk_handle handle, float height, const char* text, int len)
{
	GdipFont* font = (GdipFont*)handle.ptr;
	Gdiplus::RectF layout = { 0.0f, 0.0f, 65536.0f, 65536.0f };

	if (!font || !text)
	{
		return 0;
	}

	std::wstring string = std::wstring(text, text + len);

	Gdiplus::RectF bbox;
	nk_gdipfont_get_text_width_gdip_graphics->MeasureString(string.c_str(), -1, font->handle, layout, &bbox);
	return bbox.Width;
}

void nk_gdipfont_del(GdipFont* font)
{
	if (!font) return;
	delete font->handle;
	free(font);
}

static void nk_gdip_clipboard_paste(nk_handle usr, nk_text_edit_t* edit)
{
	HGLOBAL mem;
	SIZE_T size;
	LPCWSTR wstr;
	int utf8size;
	char* utf8;
	(void)usr;

	if (!IsClipboardFormatAvailable(CF_UNICODETEXT) && OpenClipboard(NULL))
		return;

	mem = (HGLOBAL)GetClipboardData(CF_UNICODETEXT);
	if (!mem) {
		CloseClipboard();
		return;
	}

	size = GlobalSize(mem) - 1;
	if (!size) {
		CloseClipboard();
		return;
	}

	wstr = (LPCWSTR)GlobalLock(mem);
	if (!wstr) {
		CloseClipboard();
		return;
	}

	utf8size = WideCharToMultiByte(CP_UTF8, 0, wstr, (int)(size / sizeof(wchar_t)), NULL, 0, NULL, NULL);
	if (!utf8size) {
		GlobalUnlock(mem);
		CloseClipboard();
		return;
	}

	utf8 = (char*)malloc(utf8size);
	if (!utf8) {
		GlobalUnlock(mem);
		CloseClipboard();
		return;
	}

	WideCharToMultiByte(CP_UTF8, 0, wstr, (int)(size / sizeof(wchar_t)), utf8, utf8size, NULL, NULL);
	nk_textedit_paste(edit, utf8, utf8size);
	free(utf8);
	GlobalUnlock(mem);
	CloseClipboard();
}

static void nk_gdip_clipboard_copy(nk_handle usr, const char* text, int len)
{
	HGLOBAL mem;
	wchar_t* wstr;
	int wsize;
	(void)usr;

	if (!OpenClipboard(NULL))
		return;

	wsize = MultiByteToWideChar(CP_UTF8, 0, text, len, NULL, 0);
	if (!wsize) {
		CloseClipboard();
		return;
	}

	mem = (HGLOBAL)GlobalAlloc(GMEM_MOVEABLE, (wsize + 1) * sizeof(wchar_t));
	if (!mem) {
		CloseClipboard();
		return;
	}

	wstr = (wchar_t*)GlobalLock(mem);
	if (!wstr) {
		GlobalFree(mem);
		CloseClipboard();
		return;
	}

	MultiByteToWideChar(CP_UTF8, 0, text, len, wstr, wsize);
	wstr[wsize] = 0;
	GlobalUnlock(mem);
	if (!SetClipboardData(CF_UNICODETEXT, mem))
		GlobalFree(mem);
	CloseClipboard();
}

NK_API gdip_context nk_gdip_init(HWND hwnd, unsigned int width, unsigned int height)
{
	gdip_context gdip;
	Gdiplus::GdiplusStartupInput startup = Gdiplus::GdiplusStartupInput(); // { 1, NULL, FALSE, TRUE }
	Gdiplus::GdiplusStartup(&gdip.token, &startup, NULL);

	gdip.window = new Gdiplus::Graphics(hwnd);
	gdip.bitmap = new Gdiplus::Bitmap(width, height, gdip.window);
	gdip.graphics = new Gdiplus::Graphics(gdip.bitmap);
	nk_gdipfont_get_text_width_gdip_graphics = gdip.graphics;
	gdip.pen = new Gdiplus::Pen(Gdiplus::Color::Black, 1.0f),
	gdip.brush = new Gdiplus::SolidBrush(0);
	gdip.format = new Gdiplus::StringFormat(Gdiplus::StringFormatFlagsNoFitBlackBox |
		Gdiplus::StringFormatFlagsMeasureTrailingSpaces |Gdiplus::StringFormatFlagsNoWrap |
		Gdiplus::StringFormatFlagsNoClip);
	gdip.format->SetTrimming(Gdiplus::StringTrimmingNone);

	for (int i = 0; i < sizeof(gdip.fontCollection) / sizeof(gdip.fontCollection[0]); i++)
	{
		gdip.fontCollection[i] = NULL;
	}

	nk_init_default(&gdip.nk_ctx, NULL);
	gdip.nk_ctx.clip.copy = nk_gdip_clipboard_copy;
	gdip.nk_ctx.clip.paste = nk_gdip_clipboard_paste;
	gdip.curFontCollection = 0;
	return gdip;
}

NK_API void nk_gdip_set_font(gdip_context& gdip, GdipFont* gdipfont)
{
	nk_user_font_t* font = &gdipfont->nk;
	font->userdata = nk_handle_ptr(gdipfont);
	font->height = gdipfont->handle->GetSize();
	font->width = nk_gdipfont_get_text_width;
	nk_style_set_font(&gdip.nk_ctx, font);
}

NK_API int nk_gdip_handle_event(gdip_context& gdip, HWND wnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (msg)
	{
	case WM_SIZE:
		if (gdip.window)
		{
			unsigned int width = LOWORD(lparam);
			unsigned int height = HIWORD(lparam);
			delete gdip.window;
			delete gdip.graphics;
			delete gdip.bitmap;
			gdip.window = new Gdiplus::Graphics(wnd);
			gdip.bitmap = new Gdiplus::Bitmap(width, height, gdip.window);
			gdip.graphics = new Gdiplus::Graphics(gdip.bitmap);
			nk_gdipfont_get_text_width_gdip_graphics = gdip.graphics;
			
		}
		break;

	case WM_PAINT:
	{
		PAINTSTRUCT paint;
		HDC dc = BeginPaint(wnd, &paint);
		Gdiplus::Graphics* graphics = new Gdiplus::Graphics(dc);
		nk_gdip_blit(gdip, graphics);
		delete graphics;
		EndPaint(wnd, &paint);
		return 1;
	}

	case WM_KEYDOWN:
	case WM_KEYUP:
	case WM_SYSKEYDOWN:
	case WM_SYSKEYUP:
	{
		int down = !((lparam >> 31) & 1);
		int ctrl = GetKeyState(VK_CONTROL) & (1 << 15);

		switch (wparam)
		{
		case VK_SHIFT:
		case VK_LSHIFT:
		case VK_RSHIFT:
			nk_input_key(&gdip.nk_ctx, NK_KEY_SHIFT, down);
			return 1;

		case VK_DELETE:
			nk_input_key(&gdip.nk_ctx, NK_KEY_DEL, down);
			return 1;

		case VK_RETURN:
			nk_input_key(&gdip.nk_ctx, NK_KEY_ENTER, down);
			return 1;

		case VK_TAB:
			nk_input_key(&gdip.nk_ctx, NK_KEY_TAB, down);
			return 1;

		case VK_LEFT:
			if (ctrl)
				nk_input_key(&gdip.nk_ctx, NK_KEY_TEXT_WORD_LEFT, down);
			else
				nk_input_key(&gdip.nk_ctx, NK_KEY_LEFT, down);
			return 1;

		case VK_RIGHT:
			if (ctrl)
				nk_input_key(&gdip.nk_ctx, NK_KEY_TEXT_WORD_RIGHT, down);
			else
				nk_input_key(&gdip.nk_ctx, NK_KEY_RIGHT, down);
			return 1;

		case VK_BACK:
			nk_input_key(&gdip.nk_ctx, NK_KEY_BACKSPACE, down);
			return 1;

		case VK_HOME:
			nk_input_key(&gdip.nk_ctx, NK_KEY_TEXT_START, down);
			nk_input_key(&gdip.nk_ctx, NK_KEY_SCROLL_START, down);
			return 1;

		case VK_END:
			nk_input_key(&gdip.nk_ctx, NK_KEY_TEXT_END, down);
			nk_input_key(&gdip.nk_ctx, NK_KEY_SCROLL_END, down);
			return 1;

		case VK_NEXT:
			nk_input_key(&gdip.nk_ctx, NK_KEY_SCROLL_DOWN, down);
			return 1;

		case VK_PRIOR:
			nk_input_key(&gdip.nk_ctx, NK_KEY_SCROLL_UP, down);
			return 1;

		case 'C':
			if (ctrl) {
				nk_input_key(&gdip.nk_ctx, NK_KEY_COPY, down);
				return 1;
			}
			break;

		case 'V':
			if (ctrl) {
				nk_input_key(&gdip.nk_ctx, NK_KEY_PASTE, down);
				return 1;
			}
			break;

		case 'X':
			if (ctrl) {
				nk_input_key(&gdip.nk_ctx, NK_KEY_CUT, down);
				return 1;
			}
			break;

		case 'Z':
			if (ctrl) {
				nk_input_key(&gdip.nk_ctx, NK_KEY_TEXT_UNDO, down);
				return 1;
			}
			break;

		case 'R':
			if (ctrl) {
				nk_input_key(&gdip.nk_ctx, NK_KEY_TEXT_REDO, down);
				return 1;
			}
			break;
		}
		return 0;
	}

	case WM_CHAR:
		if (wparam >= 32)
		{
			nk_input_unicode(&gdip.nk_ctx, (nk_rune)wparam);
			return 1;
		}
		break;

	case WM_LBUTTONDOWN:
		nk_input_button(&gdip.nk_ctx, NK_BUTTON_LEFT, (short)LOWORD(lparam), (short)HIWORD(lparam), 1);
		SetCapture(wnd);
		return 1;

	case WM_LBUTTONUP:
		nk_input_button(&gdip.nk_ctx, NK_BUTTON_DOUBLE, (short)LOWORD(lparam), (short)HIWORD(lparam), 0);
		nk_input_button(&gdip.nk_ctx, NK_BUTTON_LEFT, (short)LOWORD(lparam), (short)HIWORD(lparam), 0);
		ReleaseCapture();
		return 1;

	case WM_RBUTTONDOWN:
		nk_input_button(&gdip.nk_ctx, NK_BUTTON_RIGHT, (short)LOWORD(lparam), (short)HIWORD(lparam), 1);
		SetCapture(wnd);
		return 1;

	case WM_RBUTTONUP:
		nk_input_button(&gdip.nk_ctx, NK_BUTTON_RIGHT, (short)LOWORD(lparam), (short)HIWORD(lparam), 0);
		ReleaseCapture();
		return 1;

	case WM_MBUTTONDOWN:
		nk_input_button(&gdip.nk_ctx, NK_BUTTON_MIDDLE, (short)LOWORD(lparam), (short)HIWORD(lparam), 1);
		SetCapture(wnd);
		return 1;

	case WM_MBUTTONUP:
		nk_input_button(&gdip.nk_ctx, NK_BUTTON_MIDDLE, (short)LOWORD(lparam), (short)HIWORD(lparam), 0);
		ReleaseCapture();
		return 1;

	case WM_MOUSEWHEEL:
		nk_input_scroll(&gdip.nk_ctx, nk_vec2(0, (float)(short)HIWORD(wparam) / WHEEL_DELTA));
		return 1;

	case WM_MOUSEMOVE:
		nk_input_motion(&gdip.nk_ctx, (short)LOWORD(lparam), (short)HIWORD(lparam));
		return 1;

	case WM_LBUTTONDBLCLK:
		nk_input_button(&gdip.nk_ctx, NK_BUTTON_DOUBLE, (short)LOWORD(lparam), (short)HIWORD(lparam), 1);
		return 1;
	}

	return 0;
}

NK_API void nk_gdip_shutdown(gdip_context& gdip)
{
	for (int i = 0; i < gdip.curFontCollection; i++)
	{
		delete gdip.fontCollection[i];
	}

	delete gdip.window;
	delete gdip.graphics;
	nk_gdipfont_get_text_width_gdip_graphics = nullptr;
	delete gdip.bitmap;
	delete gdip.pen;
	delete gdip.brush;
	delete gdip.format;

	Gdiplus::GdiplusShutdown(gdip.token);

	nk_free(&gdip.nk_ctx);
}

NK_API void nk_gdip_prerender_gui(gdip_context& gdip, nk_anti_aliasing AA)
{
	const nk_command_t* cmd;

	gdip.graphics->SetTextRenderingHint(AA != NK_ANTI_ALIASING_OFF ?
		Gdiplus::TextRenderingHintClearTypeGridFit : Gdiplus::TextRenderingHintSingleBitPerPixelGridFit);
	gdip.graphics->SetSmoothingMode(AA != NK_ANTI_ALIASING_OFF ?
		Gdiplus::SmoothingModeHighQuality : Gdiplus::SmoothingModeNone);

	nk_foreach(cmd, &gdip.nk_ctx)
	{
		switch (cmd->type) {
		case NK_COMMAND_NOP: break;
		case NK_COMMAND_SCISSOR: {
			const nk_command_scissor* s = (const nk_command_scissor*)cmd;
			nk_gdip_scissor(gdip, s->x, s->y, s->w, s->h);
		} break;
		case NK_COMMAND_LINE: {
			const nk_command_line* l = (const nk_command_line*)cmd;
			nk_gdip_stroke_line(gdip, l->begin.x, l->begin.y, l->end.x,
				l->end.y, l->line_thickness, l->color);
		} break;
		case NK_COMMAND_RECT: {
			const nk_command_rect* r = (const nk_command_rect*)cmd;
			nk_gdip_stroke_rect(gdip, r->x, r->y, r->w, r->h,
				(unsigned short)r->rounding, r->line_thickness, r->color);
		} break;
		case NK_COMMAND_RECT_FILLED: {
			const nk_command_rect_filled* r = (const nk_command_rect_filled*)cmd;
			nk_gdip_fill_rect(gdip, r->x, r->y, r->w, r->h,
				(unsigned short)r->rounding, r->color);
		} break;
		case NK_COMMAND_CIRCLE: {
			const nk_command_circle* c = (const nk_command_circle*)cmd;
			nk_gdip_stroke_circle(gdip, c->x, c->y, c->w, c->h, c->line_thickness, c->color);
		} break;
		case NK_COMMAND_CIRCLE_FILLED: {
			const nk_command_circle_filled* c = (const nk_command_circle_filled*)cmd;
			nk_gdip_fill_circle(gdip, c->x, c->y, c->w, c->h, c->color);
		} break;
		case NK_COMMAND_TRIANGLE: {
			const nk_command_triangle* t = (const nk_command_triangle*)cmd;
			nk_gdip_stroke_triangle(gdip, t->a.x, t->a.y, t->b.x, t->b.y,
				t->c.x, t->c.y, t->line_thickness, t->color);
		} break;
		case NK_COMMAND_TRIANGLE_FILLED: {
			const nk_command_triangle_filled* t = (const nk_command_triangle_filled*)cmd;
			nk_gdip_fill_triangle(gdip, t->a.x, t->a.y, t->b.x, t->b.y,
				t->c.x, t->c.y, t->color);
		} break;
		case NK_COMMAND_POLYGON: {
			const nk_command_polygon* p = (const nk_command_polygon*)cmd;
			nk_gdip_stroke_polygon(gdip, p->points, p->point_count, p->line_thickness, p->color);
		} break;
		case NK_COMMAND_POLYGON_FILLED: {
			const nk_command_polygon_filled* p = (const nk_command_polygon_filled*)cmd;
			nk_gdip_fill_polygon(gdip, p->points, p->point_count, p->color);
		} break;
		case NK_COMMAND_POLYLINE: {
			const nk_command_polyline* p = (const nk_command_polyline*)cmd;
			nk_gdip_stroke_polyline(gdip, p->points, p->point_count, p->line_thickness, p->color);
		} break;
		case NK_COMMAND_TEXT: {
			const nk_command_text* t = (const nk_command_text*)cmd;
			nk_gdip_draw_text(gdip, t->x, t->y, t->w, t->h,
				std::wstring(t->string, t->string + t->length),
				(GdipFont*)t->font->userdata.ptr, t->foreground);
		} break;
		case NK_COMMAND_CURVE: {
			const nk_command_curve* q = (const nk_command_curve*)cmd;
			nk_gdip_stroke_curve(gdip, q->begin, q->ctrl[0], q->ctrl[1],
				q->end, q->line_thickness, q->color);
		} break;
		case NK_COMMAND_IMAGE: {
			const nk_command_image* i = (const nk_command_image*)cmd;
			nk_gdip_draw_image(gdip, i->x, i->y, i->w, i->h, i->img);
		} break;
		case NK_COMMAND_RECT_MULTI_COLOR:
		case NK_COMMAND_ARC:
		case NK_COMMAND_ARC_FILLED:
		default: break;
		}
	}
}

NK_API void nk_gdip_render_gui(gdip_context& gdip, nk_anti_aliasing AA)
{
	nk_gdip_prerender_gui(gdip, AA);
	nk_gdip_blit(gdip, gdip.window);
	nk_clear(&gdip.nk_ctx);
}

NK_API void nk_gdip_render(gdip_context& gdip, nk_anti_aliasing AA, nk_color_t clear)
{
	nk_gdip_clear(gdip, clear);
	nk_gdip_render_gui(gdip, AA);
}
