#pragma once

#include <exporter/codinterface.hpp>

int nk_checkbox_label(struct nk_context* ctx, const char* label, bool* active);

namespace gui
{
	extern void main(codinterface::exporter& exporter);
};