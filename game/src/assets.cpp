#include "assets.h"

#include <algorithm>
#include <cstdio>

#include <lua.hpp>

static bool ReadNumberField(lua_State *L, const char *File, const char *Name, const char *Field, f32 *Out)
{
    lua_getfield(L, -1, Field);
    int IsNumber = 0;
    const lua_Number Value = lua_tonumberx(L, -1, &IsNumber);
    lua_pop(L, 1);
    if(!IsNumber)
    {
        fprintf(stderr, "%s: %s.%s must be a number\n", File, Name, Field);
        return false;
    }
    *Out = (f32)Value;
    return true;
}

static bool ReadColorField(lua_State *L, const char *File, const char *Name, float4 *Out)
{
    lua_getfield(L, -1, "color");
    bool Ok = lua_istable(L, -1) && lua_rawlen(L, -1) == 3;
    *Out = float4(1.0f);
    for(int I = 0; Ok && I < 3; ++I)
    {
        lua_rawgeti(L, -1, I + 1);
        int IsNumber = 0;
        (*Out)[I] = (f32)lua_tonumberx(L, -1, &IsNumber);
        Ok = IsNumber;
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    if(!Ok) fprintf(stderr, "%s: %s.color must be { r, g, b }\n", File, Name);
    return Ok;
}

static bool ReadIntField(lua_State *L, const char *File, const char *Name, const char *Field, s32 Min, s32 *Out)
{
    lua_getfield(L, -1, Field);
    int IsInteger = 0;
    const lua_Integer Value = lua_tointegerx(L, -1, &IsInteger);
    lua_pop(L, 1);
    if(!IsInteger || Value < Min)
    {
        fprintf(stderr, "%s: %s.%s must be a whole number >= %d\n", File, Name, Field, Min);
        return false;
    }
    *Out = (s32)Value;
    return true;
}

static bool ReadSizeField(lua_State *L, const char *File, const char *Name, int2 *Out)
{
    lua_getfield(L, -1, "size");
    bool Ok = lua_istable(L, -1) && lua_rawlen(L, -1) == 2;
    for(int I = 0; Ok && I < 2; ++I)
    {
        lua_rawgeti(L, -1, I + 1);
        int IsInteger = 0;
        (*Out)[I] = (s32)lua_tointegerx(L, -1, &IsInteger);
        Ok = IsInteger && (*Out)[I] >= 1;
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    if(!Ok) fprintf(stderr, "%s: %s.size must be { width, height } of whole numbers >= 1\n", File, Name);
    return Ok;
}

static bool ReadStringField(lua_State *L, const char *File, const char *Name, const char *Field, std::string *Out)
{
    lua_getfield(L, -1, Field);
    const bool Ok = lua_type(L, -1) == LUA_TSTRING;
    if(Ok) *Out = lua_tostring(L, -1);
    lua_pop(L, 1);
    if(!Ok) fprintf(stderr, "%s: %s.%s must be a string\n", File, Name, Field);
    return Ok;
}

static s32 FindName(const std::vector<std::string> &Names, const char *Name)
{
    for(size_t I = 0; I < Names.size(); ++I)
    {
        if(Names[I] == Name) return (s32)I;
    }
    return -1;
}

static bool LoadTextures(lua_State *L, leis2d::renderer *Renderer, const char *Directory, const char *File, assets *Assets)
{
    lua_getfield(L, -1, "textures");
    if(!lua_istable(L, -1))
    {
        fprintf(stderr, "%s: textures must be a table\n", File);
        return false;
    }

    lua_pushnil(L);
    while(lua_next(L, -2))
    {
        if(lua_type(L, -2) != LUA_TSTRING || lua_type(L, -1) != LUA_TSTRING)
        {
            fprintf(stderr, "%s: textures entries must look like name = \"file.png\"\n", File);
            return false;
        }
        const std::string Name = lua_tostring(L, -2);
        const std::string Path = std::string(Directory) + lua_tostring(L, -1);
        lua_pop(L, 1);

        const leis2d::texture_handle Texture = leis2d::LoadTexture(Renderer, Path.c_str());
        if(!leis2d::IsValid(Texture))
        {
            fprintf(stderr, "%s: textures.%s can't load '%s'\n", File, Name.c_str(), Path.c_str());
            return false;
        }
        Assets->TextureNames.push_back(Name);
        Assets->Textures.push_back(Texture);
    }
    lua_pop(L, 1);
    return true;
}

static bool LoadSprites(lua_State *L, const char *File, assets *Assets)
{
    lua_getfield(L, -1, "sprites");
    if(!lua_istable(L, -1))
    {
        fprintf(stderr, "%s: sprites must be a table\n", File);
        return false;
    }

    lua_pushnil(L);
    while(lua_next(L, -2))
    {
        if(lua_type(L, -2) != LUA_TSTRING || !lua_istable(L, -1))
        {
            fprintf(stderr, "%s: sprites entries must look like name = { ... }\n", File);
            return false;
        }
        const std::string Name = "sprites." + std::string(lua_tostring(L, -2));

        lua_getfield(L, -1, "texture");
        const char *TextureName = lua_tostring(L, -1);
        const s32 TextureIndex = TextureName ? FindName(Assets->TextureNames, TextureName) : -1;
        lua_pop(L, 1);
        if(TextureIndex < 0)
        {
            fprintf(stderr, "%s: %s.texture must name an entry in textures\n", File, Name.c_str());
            return false;
        }

        f32 X, Y, W, H;
        if(!ReadNumberField(L, File, Name.c_str(), "x", &X)) return false;
        if(!ReadNumberField(L, File, Name.c_str(), "y", &Y)) return false;
        if(!ReadNumberField(L, File, Name.c_str(), "w", &W)) return false;
        if(!ReadNumberField(L, File, Name.c_str(), "h", &H)) return false;
        if(W <= 0.0f || H <= 0.0f)
        {
            fprintf(stderr, "%s: %s.w and h must be positive\n", File, Name.c_str());
            return false;
        }

        Assets->SpriteNames.push_back(lua_tostring(L, -2));
        Assets->Sprites.push_back({.Texture = Assets->Textures[TextureIndex], .Source = {{X, Y}, {W, H}}});
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    return true;
}

static bool LoadItems(lua_State *L, const char *File, assets *Assets)
{
    std::vector<std::pair<std::string, float4>> Items;
    lua_pushnil(L);
    while(lua_next(L, -2))
    {
        if(lua_type(L, -2) != LUA_TSTRING || !lua_istable(L, -1))
        {
            fprintf(stderr, "%s: entries must look like name = { ... }\n", File);
            return false;
        }
        float4 Color;
        if(!ReadColorField(L, File, lua_tostring(L, -2), &Color)) return false;
        Items.push_back({lua_tostring(L, -2), Color});
        lua_pop(L, 1);
    }
    std::sort(Items.begin(), Items.end(), [](const auto &A, const auto &B) { return A.first < B.first; });

    Assets->ItemNames.assign(1, "none");
    Assets->ItemColors.assign(1, float4(1.0f, 0.0f, 1.0f, 1.0f));
    for(const auto &[Name, Color] : Items)
    {
        Assets->ItemNames.push_back(Name);
        Assets->ItemColors.push_back(Color);
    }
    return true;
}

static bool ReadBuilding(lua_State *L, const char *File, const assets &Assets, building_proto *Proto)
{
    const char *Name = Proto->Name.c_str();
    std::string Kind;
    if(!ReadStringField(L, File, Name, "kind", &Kind)) return false;
    if(!ReadSizeField(L, File, Name, &Proto->Size)) return false;
    if(!ReadColorField(L, File, Name, &Proto->Color)) return false;

    if(Kind == "belt")
    {
        Proto->Kind = building_kind::BELT;
        return ReadIntField(L, File, Name, "speed", 1, &Proto->Speed);
    }
    if(Kind == "spawner")
    {
        Proto->Kind = building_kind::SPAWNER;
        std::string Item;
        if(!ReadStringField(L, File, Name, "item", &Item)) return false;
        const s32 ItemIndex = FindName(Assets.ItemNames, Item.c_str());
        if(ItemIndex <= 0)
        {
            fprintf(stderr, "%s: %s.item must name an entry in items.lua\n", File, Name);
            return false;
        }
        Proto->Item = (u16)ItemIndex;
        return ReadIntField(L, File, Name, "interval", 1, &Proto->Interval);
    }
    if(Kind == "sink")
    {
        Proto->Kind = building_kind::SINK;
        return true;
    }
    if(Kind == "splitter")
    {
        Proto->Kind = building_kind::SPLITTER;
        return true;
    }
    fprintf(stderr, "%s: %s.kind '%s' is not one of belt, spawner, sink, splitter\n", File, Name, Kind.c_str());
    return false;
}

static bool LoadBuildings(lua_State *L, const char *File, assets *Assets)
{
    lua_pushnil(L);
    while(lua_next(L, -2))
    {
        if(lua_type(L, -2) != LUA_TSTRING || !lua_istable(L, -1))
        {
            fprintf(stderr, "%s: entries must look like name = { ... }\n", File);
            return false;
        }
        building_proto Proto;
        Proto.Name = lua_tostring(L, -2);
        if(!ReadBuilding(L, File, *Assets, &Proto)) return false;
        Assets->Buildings.push_back(std::move(Proto));
        lua_pop(L, 1);
    }
    std::sort(Assets->Buildings.begin(), Assets->Buildings.end(), [](const auto &A, const auto &B) { return A.Name < B.Name; });
    return true;
}

static lua_State *OpenDataFile(const char *Directory, const char *File)
{
    lua_State *L = luaL_newstate();
    if(!L) return nullptr;

    const std::string Path = std::string(Directory) + File;
    if(luaL_dofile(L, Path.c_str()) != LUA_OK)
    {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
    }
    else if(!lua_istable(L, -1))
    {
        fprintf(stderr, "%s: must return a table\n", File);
    }
    else
    {
        return L;
    }
    lua_close(L);
    return nullptr;
}

bool LoadAssets(leis2d::renderer *Renderer, const char *Directory, assets *Assets)
{
    lua_State *L = OpenDataFile(Directory, "sprites.lua");
    if(!L) return false;
    bool Ok = LoadTextures(L, Renderer, Directory, "sprites.lua", Assets) && LoadSprites(L, "sprites.lua", Assets);
    lua_close(L);
    if(!Ok) return false;

    L = OpenDataFile(Directory, "items.lua");
    if(!L) return false;
    Ok = LoadItems(L, "items.lua", Assets);
    lua_close(L);
    if(!Ok) return false;

    L = OpenDataFile(Directory, "buildings.lua");
    if(!L) return false;
    Ok = LoadBuildings(L, "buildings.lua", Assets);
    lua_close(L);
    return Ok;
}

const sprite_asset *FindSprite(const assets &Assets, const char *Name)
{
    const s32 Index = FindName(Assets.SpriteNames, Name);
    if(Index < 0) fprintf(stderr, "assets: no sprite named '%s'\n", Name);
    return Index < 0 ? nullptr : &Assets.Sprites[Index];
}

u16 FindItem(const assets &Assets, const char *Name)
{
    const s32 Index = FindName(Assets.ItemNames, Name);
    if(Index <= 0) fprintf(stderr, "assets: no item named '%s'\n", Name);
    return Index <= 0 ? 0 : (u16)Index;
}

const building_proto *FindBuilding(const assets &Assets, const char *Name)
{
    for(const building_proto &Proto : Assets.Buildings)
    {
        if(Proto.Name == Name) return &Proto;
    }
    fprintf(stderr, "assets: no building named '%s'\n", Name);
    return nullptr;
}
