#pragma once
#include "banner_patterns.hpp"
namespace mc {
// Bounded preview into caller-owned 320x240 RGB565 console storage.
// Native wrapper additionally checks active console framebuffer identity.
bool composite_banner_console_preview(const BannerTile&,int x,int y,std::uint16_t* rgb565,std::size_t pixels);
bool draw_bottom_banner_preview(const BannerTile&,int x,int y,const void* console_framebuffer);
}
