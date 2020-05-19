#include <stdafx.hpp>
#include "window.hpp"
#include <resources/resources.hpp>
#include "gui.hpp"

namespace gui
{
	enum class tab
	{
		MAIN,
		ADVANCED,
		ABOUT,
	};

	enum class fps
	{
		FPS25,
		FPS50,
		FPS100,
	};

	enum class timescale
	{
		X1,
		X10,
	};

	void main(codinterface::exporter& exporter)
	{
		uint16_t width = 300;
		uint16_t height = 350;

		auto gray15 = nk_rgb(15, 15, 15);
		auto gray26 = nk_rgb(26, 26, 26);
		auto gray40 = nk_rgb(40, 40, 40);
		auto gray50 = nk_rgb(50, 50, 50);
		auto gray60 = nk_rgb(60, 60, 60);
		auto gray80 = nk_rgb(80, 80, 80);

		auto backgroundColor = gray26;

		auto wnd = window::window(L"IWXD", width, height);
		auto iwxd_icon = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::b_logo_png, rcs::img::b_logo_png_size);
		wnd.setIcon(iwxd_icon);

		auto about = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::about_png, rcs::img::about_png_size);
		auto rewindButton = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::rewindButton_png, rcs::img::rewindButton_png_size);
		auto recordButton = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::recordButton_png, rcs::img::recordButton_png_size);
		auto stopButton = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::stopButton_png, rcs::img::stopButton_png_size);
		auto playButton = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::playButton_png, rcs::img::playButton_png_size);
		auto pauseButton = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::pauseButton_png, rcs::img::pauseButton_png_size);
		auto exportMapButton = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::exportMapButton_png, rcs::img::exportMapButton_png_size);

		GdipFont* consolas12 = nk_gdipfont_create(L"Consolas", 12);
		GdipFont* modernSans12 = nk_gdipfont_create_from_memory(wnd.gdip, rcs::fnt::ModernSans_Light_otf, rcs::fnt::ModernSans_Light_otf_size, 12);
		GdipFont* modernSans16 = nk_gdipfont_create_from_memory(wnd.gdip, rcs::fnt::ModernSans_Light_otf, rcs::fnt::ModernSans_Light_otf_size, 16);
		nk_gdip_set_font(wnd.gdip, modernSans16);

		nk_style_property* globalPropStyle = &wnd.gdip.nk_ctx.style.property;
		globalPropStyle->border = 2;
		globalPropStyle->rounding = 5;

		nk_style_toggle* globalToggleStyle = &wnd.gdip.nk_ctx.style.checkbox;
		globalToggleStyle->border = 0;
		globalToggleStyle->normal = nk_style_item_color(gray15);
		globalToggleStyle->hover = nk_style_item_color(gray40);
		globalToggleStyle->cursor_hover = nk_style_item_color(gray60);
		globalToggleStyle->cursor_normal = nk_style_item_color(gray80);

		nk_style_window* globalWindowStyle = &wnd.gdip.nk_ctx.style.window;
		globalWindowStyle->border = 0;
		globalWindowStyle->padding = nk_vec2(0, 0);
		globalWindowStyle->background = backgroundColor;
		globalWindowStyle->fixed_background = nk_style_item_color(backgroundColor);

		nk_style_button tabStyle = wnd.gdip.nk_ctx.style.button;
		tabStyle.border = 0;
		tabStyle.rounding = 0;
		tabStyle.normal = nk_style_item_color(gray15);
		tabStyle.hover = nk_style_item_color(gray40);
		tabStyle.active = nk_style_item_color(backgroundColor);

		nk_style_button activeTabStyle = tabStyle;
		activeTabStyle.normal = nk_style_item_color(backgroundColor);
		activeTabStyle.hover = nk_style_item_color(backgroundColor);
		activeTabStyle.active = nk_style_item_color(backgroundColor);

		nk_style_button bigButtonStyle = wnd.gdip.nk_ctx.style.button;
		bigButtonStyle.border = 2;
		bigButtonStyle.rounding = 5;
		bigButtonStyle.image_padding = nk_vec2(0, 0);
		bigButtonStyle.normal = nk_style_item_color(gray50);
		bigButtonStyle.hover = nk_style_item_color(gray60);
		bigButtonStyle.active = nk_style_item_color(gray80);

		nk_style_button inactiveBox = wnd.gdip.nk_ctx.style.button;
		inactiveBox.border = 1;
		inactiveBox.rounding = 3;
		inactiveBox.normal = nk_style_item_color(gray50);
		inactiveBox.hover = nk_style_item_color(gray50);
		inactiveBox.active = nk_style_item_color(gray50);

		nk_style_button smallButtonStyle = wnd.gdip.nk_ctx.style.button;
		smallButtonStyle.border = 1;
		smallButtonStyle.rounding = 3;

		nk_style_button activeSmallButtonStyle = smallButtonStyle;
		activeSmallButtonStyle.normal = nk_style_item_color(gray80);
		activeSmallButtonStyle.hover = nk_style_item_color(gray80);
		activeSmallButtonStyle.active = nk_style_item_color(gray80);

		bool demoIsPlaying = false;
		tab topTab = tab::MAIN;
		fps demoFps = fps::FPS50;
		timescale demoTimescale = timescale::X1;

		codinterface::input_interface input;

		while (wnd.handleInput())
		{
			auto ctx = &wnd.gdip.nk_ctx;

			auto output = exporter.getOutput();
			
			auto bounds = nk_rect(-1, -1, (float)(width + 1), (float)(height + 1));
			if (nk_begin(ctx, "", bounds, NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND))
			{
				nk_layout_space_begin(ctx, NK_STATIC, height, INT_MAX);

				nk_layout_space_push(ctx, nk_rect(0, 0, 101, 25));
				if (nk_button_label_styled(ctx, topTab == tab::MAIN ? &activeTabStyle : &tabStyle, "MAIN"))
				{
					topTab = tab::MAIN;
				}
				nk_layout_space_push(ctx, nk_rect(100, 0, 101, 25));
				if (nk_button_label_styled(ctx, topTab == tab::ADVANCED ? &activeTabStyle : &tabStyle, "ADVANCED"))
				{
					topTab = tab::ADVANCED;
				}
				nk_layout_space_push(ctx, nk_rect(200, 0, 101, 25));
				if (nk_button_label_styled(ctx, topTab == tab::ABOUT ? &activeTabStyle : &tabStyle, "ABOUT"))
				{
					topTab = tab::ABOUT;
				}

				if (topTab == tab::MAIN)
				{
					if (exporter.isDemoLoaded())
					{
						nk_layout_space_push(ctx, nk_rect(15, 50, 80, 80));
						if (nk_button_image_styled(ctx, &bigButtonStyle, rewindButton))
						{
							// TODO: rewind
						}

						nk_layout_space_push(ctx, nk_rect(110, 50, 80, 80));
						if (!output.isRecording)
						{
							if (nk_button_image_styled(ctx, &bigButtonStyle, recordButton))
							{
								exporter.setCommand(codinterface::command::START_RECORDING);
							}
						}
						else
						{
							if (nk_button_image_styled(ctx, &bigButtonStyle, stopButton))
							{
								exporter.setCommand(codinterface::command::STOP_RECORDING);
							}
						}

						nk_gdip_set_font(wnd.gdip, consolas12);
						nk_layout_space_push(ctx, nk_rect(205, 50, 37, 25));
						if (nk_button_label_styled(ctx, demoTimescale == timescale::X1 ? &activeSmallButtonStyle : &smallButtonStyle, "x1"))
						{
							demoTimescale = timescale::X1;
						}
						nk_layout_space_push(ctx, nk_rect(248, 50, 37, 25));
						if (nk_button_label_styled(ctx, demoTimescale == timescale::X10 ? &activeSmallButtonStyle : &smallButtonStyle, "x10"))
						{
							demoTimescale = timescale::X10;
						}
						nk_gdip_set_font(wnd.gdip, modernSans16);
				
						nk_layout_space_push(ctx, nk_rect(205, 80, 80, 50));
						if (demoIsPlaying)
						{
							if (nk_button_image_styled(ctx, &bigButtonStyle, pauseButton))
							{
								demoIsPlaying = false;
							}
						}
						else
						{
							if (nk_button_image_styled(ctx, &bigButtonStyle, playButton))
							{
								demoIsPlaying = true;
							}
						}
					}
					else
					{
						nk_layout_space_push(ctx, nk_rect(15, 50, 270, 80));
						nk_button_label_styled(ctx, &inactiveBox, "Load a demo to start recording!");
					}

					if (exporter.isMapLoaded())
					{
						nk_layout_space_push(ctx, nk_rect(15, 150, 270, 80));
						if (nk_button_image_styled(ctx, &bigButtonStyle, exportMapButton))
						{
							exporter.setCommand(codinterface::command::EXPORT_MAP);
						}
					}
					else
					{
						nk_layout_space_push(ctx, nk_rect(15, 150, 270, 80));
						nk_button_label_styled(ctx, &inactiveBox, "Load a map to start exporting!");
					}
				}
				else if (topTab == tab::ADVANCED)
				{
					float ysize = 25;
					float yinc = ysize;
					float ypos = 75;

					float xOffset = 50;
					float xSize = width - xOffset * 2;

					nk_layout_space_push(ctx, nk_rect(0, 35, width, 40));
					nk_label(ctx, "DEMO OPTIONS", NK_TEXT_CENTERED);
					nk_layout_space_push(ctx, nk_rect(0, ypos + yinc * 3 + 20, width, 40));
					nk_label(ctx, "MAP OPTIONS", NK_TEXT_CENTERED);

					nk_gdip_set_font(wnd.gdip, consolas12);

					nk_layout_space_push(ctx, nk_rect(xOffset, ypos, xSize, ysize));
					nk_checkbox_label(ctx, "Auto Export Map", &input.demoAutoExportMap);
					ypos += yinc;
					nk_layout_space_push(ctx, nk_rect(xOffset, ypos, xSize, ysize));
					nk_checkbox_label(ctx, "Merge XModels", &input.demoMergeXModels);
					ypos += yinc;
					nk_layout_space_push(ctx, nk_rect(xOffset, ypos + 2.5f, xSize, ysize - 5));
					nk_property_int(ctx, "Time Step (ms)", 1, &input.demoTimeStep, 1000, 1, 1);
					ypos += yinc + 20 + 40;

					nk_layout_space_push(ctx, nk_rect(xOffset, ypos, xSize, ysize));
					nk_checkbox_label(ctx, "Combine Surfaces", &input.mapCombineSurfaces);
					ypos += yinc;
					nk_layout_space_push(ctx, nk_rect(xOffset, ypos, xSize, ysize));
					nk_checkbox_label(ctx, "Merge Surfaces", &input.mapMergeSurfaces);
					ypos += yinc;
					nk_layout_space_push(ctx, nk_rect(xOffset, ypos, xSize, ysize));
					nk_checkbox_label(ctx, "Merge XModels", &input.mapMergeXModels);

					nk_gdip_set_font(wnd.gdip, modernSans16);

					exporter.setInput(input);
				}
				else if (topTab == tab::ABOUT)
				{
					auto canvas = nk_window_get_canvas(ctx);
					nk_draw_image(canvas, nk_rect(0, 25, about.w, about.h), &about, nk_white);
				}

				nk_gdip_set_font(wnd.gdip, modernSans12);
				nk_layout_space_push(ctx, nk_rect(0, (float)(height - 25), 300, 25));
				nk_label(ctx, "Created by Bobbe and luckyy", NK_TEXT_ALIGN_CENTERED);
				nk_gdip_set_font(wnd.gdip, modernSans16);

				nk_layout_space_end(ctx);
			}
			nk_end(ctx);

			nk_gdip_render(wnd.gdip, NK_ANTI_ALIASING_ON, nk_black);
		}

		exporter.setCommand(codinterface::command::QUIT);
		while (!exporter.getOutput().quit) {}

		nk_gdip_image_free(wnd.gdip, iwxd_icon);

		nk_gdip_image_free(wnd.gdip, about);
		nk_gdip_image_free(wnd.gdip, rewindButton);
		nk_gdip_image_free(wnd.gdip, recordButton);
		nk_gdip_image_free(wnd.gdip, stopButton);
		nk_gdip_image_free(wnd.gdip, playButton);
		nk_gdip_image_free(wnd.gdip, pauseButton);
		nk_gdip_image_free(wnd.gdip, exportMapButton);

		nk_gdipfont_del(consolas12);
		nk_gdipfont_del(modernSans12);
		nk_gdipfont_del(modernSans16);
	}
};

int nk_checkbox_label(struct nk_context* ctx, const char* label, bool* active)
{
	int value = *active;
	auto result = nk_checkbox_label(ctx, label, &value);
	*active = value;
	return result;
}
