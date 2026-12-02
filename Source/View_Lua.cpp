#include "View_Lua.h"

#include "ViewCursor.h"
#include "EdgeFade3D.h"

#include "LuaBindings/Node3d_Lua.h"
#include "LuaBindings/Quad_Lua.h"
#include "LuaBindings/Vector_Lua.h"
#include "Nodes/3D/Camera3d.h"
#include "World.h"

#if LUA_ENABLED

int View_Lua::GetTarget(lua_State* L)
{
    ViewCursor* cursor = ViewCursor::GetActive();
    Node* target = (cursor != nullptr) ? cursor->GetTarget() : nullptr;
    if (target == nullptr)
    {
        lua_pushnil(L);
    }
    else
    {
        Node_Lua::Create(L, target);
    }
    return 1;
}

int View_Lua::Click(lua_State* /*L*/)
{
    if (ViewCursor* cursor = ViewCursor::GetActive())
    {
        cursor->Click();
    }
    return 0;
}

int View_Lua::IsOver(lua_State* L)
{
    ViewCursor* cursor = ViewCursor::GetActive();
    lua_pushboolean(L, (cursor != nullptr && cursor->GetTarget() != nullptr) ? 1 : 0);
    return 1;
}

int View_Lua::GetDwellProgress(lua_State* L)
{
    ViewCursor* cursor = ViewCursor::GetActive();
    lua_pushnumber(L, (cursor != nullptr) ? cursor->GetDwellProgress() : 0.0f);
    return 1;
}

int View_Lua::GetHitPosition(lua_State* L)
{
    ViewCursor* cursor = ViewCursor::GetActive();
    if (cursor == nullptr || !cursor->HasHit())
    {
        lua_pushnil(L);
    }
    else
    {
        // Built with the Lua Vec() constructor; Vector_Lua::Create is not exported to addons.
        const glm::vec3 hit = cursor->GetHitPosition();
        lua_getglobal(L, "Vec");
        lua_pushnumber(L, hit.x);
        lua_pushnumber(L, hit.y);
        lua_pushnumber(L, hit.z);
        lua_call(L, 3, 1);
    }
    return 1;
}

int View_Lua::SetPaused(lua_State* L)
{
    if (ViewCursor* cursor = ViewCursor::GetActive())
    {
        cursor->SetPaused(lua_toboolean(L, 1) != 0);
    }
    return 0;
}

int View_Lua::SetPointer(lua_State* L)
{
    glm::vec4 origin = CHECK_VECTOR(L, 1);
    glm::vec4 direction = CHECK_VECTOR(L, 2);
    if (ViewCursor* cursor = ViewCursor::GetActive())
    {
        cursor->SetPointer(glm::vec3(origin), glm::vec3(direction));
    }
    return 0;
}

int View_Lua::ClearPointer(lua_State* /*L*/)
{
    if (ViewCursor* cursor = ViewCursor::GetActive())
    {
        cursor->ClearPointer();
    }
    return 0;
}

int View_Lua::IsPointing(lua_State* L)
{
    ViewCursor* cursor = ViewCursor::GetActive();
    lua_pushboolean(L, (cursor != nullptr && cursor->IsPointing()) ? 1 : 0);
    return 1;
}

int View_Lua::GetEdgeFactor(lua_State* L)
{
    glm::vec4 position = CHECK_VECTOR(L, 1);
    const float radius = float(luaL_optnumber(L, 2, 0.0));
    const float margin = float(luaL_optnumber(L, 3, 0.25));

    World* world = GetWorld(0);
    Camera3D* camera = (world != nullptr) ? world->GetActiveCamera() : nullptr;
    lua_pushnumber(L, EdgeFade3D::ComputeFactor(camera, glm::vec3(position), radius, margin));
    return 1;
}

void View_Lua::Bind()
{
    lua_State* L = GetLua();
    const int startTop = lua_gettop(L);

    // Node metatables, so scripts on these nodes get the usual Node3D / Quad methods.
    int mtIndex = CreateClassMetatable(VIEW_CURSOR_LUA_NAME, VIEW_CURSOR_LUA_FLAG, QUAD_LUA_NAME);
    Node_Lua::BindCommon(L, mtIndex);
    lua_pop(L, 1);

    mtIndex = CreateClassMetatable(EDGE_FADE_3D_LUA_NAME, EDGE_FADE_3D_LUA_FLAG, NODE_3D_LUA_NAME);
    Node_Lua::BindCommon(L, mtIndex);
    lua_pop(L, 1);

    lua_newtable(L);
    int tableIdx = lua_gettop(L);

    REGISTER_TABLE_FUNC(L, tableIdx, GetTarget);
    REGISTER_TABLE_FUNC(L, tableIdx, Click);
    REGISTER_TABLE_FUNC(L, tableIdx, IsOver);
    REGISTER_TABLE_FUNC(L, tableIdx, GetDwellProgress);
    REGISTER_TABLE_FUNC(L, tableIdx, GetHitPosition);
    REGISTER_TABLE_FUNC(L, tableIdx, SetPaused);
    REGISTER_TABLE_FUNC(L, tableIdx, SetPointer);
    REGISTER_TABLE_FUNC(L, tableIdx, ClearPointer);
    REGISTER_TABLE_FUNC(L, tableIdx, IsPointing);
    REGISTER_TABLE_FUNC(L, tableIdx, GetEdgeFactor);

    lua_setglobal(L, "View");
    OCT_ASSERT(lua_gettop(L) == startTop);
}

#endif
