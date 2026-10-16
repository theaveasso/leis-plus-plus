#pragma once

#include <string>
#include <vector>

#include <leis/leis2d.h>

#include "shared.h"

struct sprite_asset
{
    leis2d::texture_handle Texture;
    leis2d::rect Source;
};

enum class building_kind : u8
{
    BELT,
    SPAWNER,
    SINK,
    SPLITTER,
};

struct building_proto
{
    std::string Name;
    building_kind Kind;
    int2 Size;
    float4 Color;
    s32 Speed = 0;
    u16 Item = 0;
    s32 Interval = 0;
};

struct assets
{
    std::vector<std::string> TextureNames;
    std::vector<leis2d::texture_handle> Textures;
    std::vector<std::string> SpriteNames;
    std::vector<sprite_asset> Sprites;
    std::vector<std::string> ItemNames;
    std::vector<float4> ItemColors;
    std::vector<building_proto> Buildings;
};

bool LoadAssets(leis2d::renderer *Renderer, const char *Directory, assets *Assets);

const sprite_asset *FindSprite(const assets &Assets, const char *Name);
u16 FindItem(const assets &Assets, const char *Name);
const building_proto *FindBuilding(const assets &Assets, const char *Name);
