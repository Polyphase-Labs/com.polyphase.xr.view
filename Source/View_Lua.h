#pragma once

#include "EngineTypes.h"
#include "Log.h"
#include "Engine.h"

#include "LuaBindings/Node_Lua.h"
#include "LuaBindings/LuaUtils.h"

#if LUA_ENABLED

// Must match the DECLARE_NODE class names so scripts attached to these nodes find their
// metatables.
#define VIEW_CURSOR_LUA_NAME "ViewCursor"
#define VIEW_CURSOR_LUA_FLAG "cfViewCursor"
#define EDGE_FADE_3D_LUA_NAME "EdgeFade3D"
#define EDGE_FADE_3D_LUA_FLAG "cfEdgeFade3D"

// The global `View` table:
//
//   View.GetTarget()            the node under the cursor, or nil
//   View.Click()                click whatever is under the cursor
//   View.IsOver()               true while the cursor is over something
//   View.GetDwellProgress()     0 to 1 while looking-to-click counts down
//   View.GetHitPosition()       where the cursor meets the 3D scene, or nil
//   View.SetPaused(paused)      stop finding things, for example while a menu animates
//   View.SetPointer(origin, direction)
//                               point along this ray instead of the view, for this frame
//   View.ClearPointer()         go back to the view straight away
//   View.IsPointing()           true while something else is pointing
//   View.GetEdgeFactor(position, radius [, margin])
//                               how visible a sphere is, 0 at the edge of the view to 1
//
// All of them work on the ViewCursor in the running scene and do nothing without one, except
// GetEdgeFactor, which only needs a camera.
struct View_Lua
{
    static int GetTarget(lua_State* L);
    static int Click(lua_State* L);
    static int IsOver(lua_State* L);
    static int GetDwellProgress(lua_State* L);
    static int GetHitPosition(lua_State* L);
    static int SetPaused(lua_State* L);
    static int SetPointer(lua_State* L);
    static int ClearPointer(lua_State* L);
    static int IsPointing(lua_State* L);
    static int GetEdgeFactor(lua_State* L);

    static void Bind();
};

#endif
