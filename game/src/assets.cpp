#include "assets.h"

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
        fprintf(stderr, "%s: sprites.%s.%s must be a number\n", File, Name, Field);
        return false;
    }
    *Out = (f32)Value;
    return true;
}

static s32 FindTextureIndex(const assets &Assets, const char *Name)
{
    for(size_t I = 0; I < Assets.TextureNames.size(); ++I)
    {
        if(Assets.TextureNames[I] == Name) return (s32)I;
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
        const std::string Name = lua_tostring(L, -2);

        lua_getfield(L, -1, "texture");
        const char *TextureName = lua_tostring(L, -1);
        const s32 TextureIndex = TextureName ? FindTextureIndex(*Assets, TextureName) : -1;
        lua_pop(L, 1);
        if(TextureIndex < 0)
        {
            fprintf(stderr, "%s: sprites.%s.texture must name an entry in textures\n", File, Name.c_str());
            return false;
        }

        f32 X, Y, W, H;
        if(!ReadNumberField(L, File, Name.c_str(), "x", &X)) return false;
        if(!ReadNumberField(L, File, Name.c_str(), "y", &Y)) return false;
        if(!ReadNumberField(L, File, Name.c_str(), "w", &W)) return false;
        if(!ReadNumberField(L, File, Name.c_str(), "h", &H)) return false;
        if(W <= 0.0f || H <= 0.0f)
        {
            fprintf(stderr, "%s: sprites.%s.w and h must be positive\n", File, Name.c_str());
            return false;
        }

        Assets->SpriteNames.push_back(Name);
        Assets->Sprites.push_back({.Texture = Assets->Textures[TextureIndex], .Source = {{X, Y}, {W, H}}});
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    return true;
}

bool LoadAssets(leis2d::renderer *Renderer, const char *Directory, const char *File, assets *Assets)
{
    const std::string Path = std::string(Directory) + File;
    lua_State *L = luaL_newstate();
    if(!L) return false;

    bool Ok = luaL_dofile(L, Path.c_str()) == LUA_OK;
    if(!Ok) fprintf(stderr, "%s\n", lua_tostring(L, -1));
    else if(!lua_istable(L, -1))
    {
        fprintf(stderr, "%s: must return a table\n", File);
        Ok = false;
    }
    Ok = Ok && LoadTextures(L, Renderer, Directory, File, Assets) && LoadSprites(L, File, Assets);

    lua_close(L);
    return Ok;
}

const sprite_asset *FindSprite(const assets &Assets, const char *Name)
{
    for(size_t I = 0; I < Assets.SpriteNames.size(); ++I)
    {
        if(Assets.SpriteNames[I] == Name) return &Assets.Sprites[I];
    }
    fprintf(stderr, "assets: no sprite named '%s'\n", Name);
    return nullptr;
}
