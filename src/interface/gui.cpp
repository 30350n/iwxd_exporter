#include <stdafx.hpp>
#include "window.hpp"
#include <resources/resources.hpp>
#include "gui.hpp"

namespace gui
{
	enum class gui_tab
	{
		MAIN,
		ADVANCED,
		ABOUT,
	};

	void main()
	{
		uint16_t width = 300;
		uint16_t height = 500;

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

		auto gui_reference = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::iw3d_ui_png, rcs::img::iw3d_ui_png_size);
		auto testImage = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::testImage_png, rcs::img::testImage_png_size);

		auto rewindButton = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::rewindButton_png, rcs::img::rewindButton_png_size);
		auto recordButton = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::recordButton_png, rcs::img::recordButton_png_size);
		auto stopButton = nk_gdip_load_image_from_memory(wnd.gdip, rcs::img::stopButton_png, rcs::img::stopButton_png_size);

		GdipFont* modernSans16 = nk_gdipfont_create_from_memory(wnd.gdip, rcs::fnt::ModernSans_Light_otf, rcs::fnt::ModernSans_Light_otf_size, 16);
		nk_gdip_set_font(wnd.gdip, modernSans16);

		nk_style_button tabButtonStyle = wnd.gdip.nk_ctx.style.button;
		tabButtonStyle.border = 0;
		tabButtonStyle.rounding = 0;
		tabButtonStyle.normal = nk_style_item_color(gray15);
		tabButtonStyle.hover = nk_style_item_color(gray40);
		tabButtonStyle.active = nk_style_item_color(backgroundColor);

		nk_style_button activeTabButtonStyle = wnd.gdip.nk_ctx.style.button;
		activeTabButtonStyle.border = 0;
		activeTabButtonStyle.rounding = 0;
		activeTabButtonStyle.normal = nk_style_item_color(backgroundColor);
		activeTabButtonStyle.hover = nk_style_item_color(backgroundColor);
		activeTabButtonStyle.active = nk_style_item_color(backgroundColor);

		nk_style_button bigButtonStyle = wnd.gdip.nk_ctx.style.button;
		bigButtonStyle.border = 2;
		bigButtonStyle.rounding = 5;
		bigButtonStyle.image_padding = nk_vec2(0, 0);
		bigButtonStyle.normal = nk_style_item_color(gray50);
		bigButtonStyle.hover = nk_style_item_color(gray60);
		bigButtonStyle.active = nk_style_item_color(gray80);


		bool isRecording = false;
		gui_tab tab = gui_tab::MAIN;

		while (wnd.handleInput())
		{
			auto ctx = &wnd.gdip.nk_ctx;
			
			auto bounds = nk_rect(-1, -1, (float)(width + 1), (float)(height + 1));
			if (nk_begin(ctx, "", bounds, NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND))
			{
				ctx->style.window.border = 0;
				ctx->style.window.padding = nk_vec2(0, 0);
				ctx->style.window.background = backgroundColor;
				ctx->style.window.fixed_background = nk_style_item_color(backgroundColor);

				auto canvas = nk_window_get_canvas(ctx);
				//nk_draw_image(canvas, nk_rect(0, 0, width, height), &gui_reference, nk_white);

				nk_layout_space_begin(ctx, NK_STATIC, 500, INT_MAX);

				if (tab == gui_tab::MAIN)
				{
					nk_layout_space_push(ctx, nk_rect(0, 0, 101, 25));
					nk_button_label_styled(ctx, &activeTabButtonStyle, "MAIN");

					nk_layout_space_push(ctx, nk_rect(100, 0, 101, 25));
					if (nk_button_label_styled(ctx, &tabButtonStyle, "ADVANCED"))
					{
						tab = gui_tab::ADVANCED;
					}

					nk_layout_space_push(ctx, nk_rect(200, 0, 101, 25));
					if (nk_button_label_styled(ctx, &tabButtonStyle, "ABOUT"))
					{
						tab = gui_tab::ABOUT;
					}

					nk_layout_space_push(ctx, nk_rect(15, 60, 80, 80));
					if (nk_button_image_styled(ctx, &bigButtonStyle, rewindButton))
					{
						// TODO: rewind
					}

					nk_layout_space_push(ctx, nk_rect(110, 60, 80, 80));
					if (!isRecording)
					{
						if (nk_button_image_styled(ctx, &bigButtonStyle, recordButton))
						{
							isRecording = true;
						}
					}
					else
					{
						if (nk_button_image_styled(ctx, &bigButtonStyle, stopButton))
						{
							isRecording = false;
						}
					}
				
					nk_layout_space_push(ctx, nk_rect(205, 60, 80, 80));
					nk_button_image_styled(ctx, &bigButtonStyle, testImage);
				}
				else if (tab == gui_tab::ADVANCED)
				{
					nk_layout_space_push(ctx, nk_rect(0, 0, 101, 25));
					if (nk_button_label_styled(ctx, &tabButtonStyle, "MAIN"))
					{
						tab = gui_tab::MAIN;
					}

					nk_layout_space_push(ctx, nk_rect(100, 0, 101, 25));
					nk_button_label_styled(ctx, &activeTabButtonStyle, "ADVANCED");

					nk_layout_space_push(ctx, nk_rect(200, 0, 101, 25));
					if (nk_button_label_styled(ctx, &tabButtonStyle, "ABOUT"))
					{
						tab = gui_tab::ABOUT;
					}
				}
				else if (tab == gui_tab::ABOUT)
				{
					nk_layout_space_push(ctx, nk_rect(0, 0, 101, 25));
					if (nk_button_label_styled(ctx, &tabButtonStyle, "MAIN"))
					{
						tab = gui_tab::MAIN;
					}

					nk_layout_space_push(ctx, nk_rect(100, 0, 101, 25));
					if (nk_button_label_styled(ctx, &tabButtonStyle, "ADVANCED"))
					{
						tab = gui_tab::ADVANCED;
					}

					nk_layout_space_push(ctx, nk_rect(200, 0, 101, 25));
					nk_button_label_styled(ctx, &activeTabButtonStyle, "ABOUT");
				}

				nk_layout_space_end(ctx);
			}
			nk_end(ctx);

			nk_gdip_render(wnd.gdip, NK_ANTI_ALIASING_ON, nk_black);
		}


		nk_gdip_image_free(wnd.gdip, iwxd_icon);

		nk_gdip_image_free(wnd.gdip, gui_reference);
		nk_gdip_image_free(wnd.gdip, testImage);

		nk_gdip_image_free(wnd.gdip, rewindButton);
		nk_gdip_image_free(wnd.gdip, recordButton);
		nk_gdip_image_free(wnd.gdip, stopButton);

		nk_gdipfont_del(modernSans16);
	}
};