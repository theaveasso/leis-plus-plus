#include "build.h"

#include "building.h"

static int2 GetBeltDragStep(int2 Delta, dir Current)
{
    if(Delta.x != 0 && Delta.y != 0)
    {
        const bool MovingAlongX = (Current == dir::RIGHT || Current == dir::LEFT);
        return MovingAlongX ? int2(0, glm::sign(Delta.y)) : int2(glm::sign(Delta.x), 0);
    }
    return glm::sign(Delta);
}

static dir GetLastStepDirection(const std::vector<int2> &Path, dir Fallback)
{
    if(Path.size() < 2) return Fallback;
    return GetStepDirection(Path.back() - Path[Path.size() - 2]);
}

static void ExtendPath(std::vector<int2> &Path, int2 Target, dir Fallback)
{
    while(Path.back() != Target)
    {
        const int2 Step = GetBeltDragStep(Target - Path.back(), GetLastStepDirection(Path, Fallback));
        const int2 Next = Path.back() + Step;
        if(Path.size() >= 2 && Next == Path[Path.size() - 2]) Path.pop_back();
        else Path.push_back(Next);
    }
}

static void PlaceBelt(world &World, int2 Tile, dir Direction)
{
    tile *T = FindTile(World, Tile);
    if(T && (T->Flags & TILE_OWNED) && T->Building == 0) T->BeltDir = Direction;
}

static void CancelBuild(build_state *State)
{
    State->Dragging = false;
    State->Path.clear();
}

dir GetPathDirection(const build_state &State, size_t I)
{
    const std::vector<int2> &Path = State.Path;
    if(I + 1 < Path.size()) return GetStepDirection(Path[I + 1] - Path[I]);
    if(Path.size() >= 2) return GetStepDirection(Path[I] - Path[I - 1]);
    return State.Direction;
}

static void SelectByNumberKey(const assets &Assets, const leis::input &Input, build_state *State)
{
    for(u16 I = 0; I < 9 && I < Assets.Buildings.size(); ++I)
    {
        if(leis::WasPressed(Input.Keys[leis::key::KEY_1 + I]))
        {
            State->Selected = I;
            CancelBuild(State);
        }
    }
}

static bool RemoveAt(world &World, int2 Tile)
{
    if(RemoveBuildingAt(World, Tile)) return true;
    tile *T = FindTile(World, Tile);
    if(!T || T->BeltDir == dir::NONE) return false;
    T->BeltDir = dir::NONE;
    return true;
}

bool UpdateBuild(world &World, const assets &Assets, const leis::input &Input, int2 Hover, build_state *State)
{
    const leis::button LeftButton = Input.Mouse[leis::mouse_button::MOUSE_BUTTON_LEFT];
    const leis::button RightButton = Input.Mouse[leis::mouse_button::MOUSE_BUTTON_RIGHT];

    if(leis::WasPressed(Input.Keys[leis::key::KEY_R])) State->Direction = RotateDirection(State->Direction);
    SelectByNumberKey(Assets, Input, State);

    const building_proto &Proto = Assets.Buildings[State->Selected];
    if(Proto.Kind != building_kind::BELT)
    {
        if(leis::WasPressed(LeftButton))
        {
            const int2 Size = GetBuildingSize(Proto, State->Direction);
            if(!CanPlaceBuilding(World, Hover, Size)) return false;
            PlaceBuilding(World, State->Selected, Hover, Size, State->Direction);
            return true;
        }
        return leis::IsDown(RightButton) && RemoveAt(World, Hover);
    }

    if(!State->Dragging && leis::WasPressed(LeftButton))
    {
        State->Dragging = true;
        State->Path.assign(1, Hover);
    }

    if(State->Dragging && (leis::WasPressed(RightButton) || leis::WasPressed(Input.Keys[leis::key::KEY_ESCAPE])))
    {
        CancelBuild(State);
        return false;
    }

    if(State->Dragging) ExtendPath(State->Path, Hover, State->Direction);

    if(State->Dragging && !leis::IsDown(LeftButton))
    {
        for(size_t I = 0; I < State->Path.size(); ++I) PlaceBelt(World, State->Path[I], GetPathDirection(*State, I));
        State->Direction = GetPathDirection(*State, State->Path.size() - 1);
        CancelBuild(State);
        return true;
    }

    return !State->Dragging && leis::IsDown(RightButton) && RemoveAt(World, Hover);
}
