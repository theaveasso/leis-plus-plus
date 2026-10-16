#pragma once

#include <string>
#include <vector>

#include <leis/leis2d.h>

struct sprite_asset
{
    leis2d::texture_handle Texture;
    leis2d::rect Source;
};

struct assets
{
    std::vector<std::string> TextureNames;
    std::vector<leis2d::texture_handle> Textures;
    std::vector<std::string> SpriteNames;
    std::vector<sprite_asset> Sprites;
};

bool LoadAssets(leis2d::renderer *Renderer, const char *Directory, const char *File, assets *Assets);

const sprite_asset *FindSprite(const assets &Assets, const char *Name);
