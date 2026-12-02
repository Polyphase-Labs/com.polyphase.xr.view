/**
 * @file ViewAddon.cpp
 * @brief Native addon: com.polyphase.xr.view, entry point.
 *
 * ViewCursor (look at things to point at them) and EdgeFade3D (fade a HUD out at the edge of
 * the view). The node types register themselves through DEFINE_NODE's static initializer;
 * FORCE_LINK_CALL keeps the linker from dropping them.
 */

#include "Plugins/PolyphasePluginAPI.h"
#include "Plugins/PolyphaseEngineAPI.h"

#include "ViewCursor.h"
#include "EdgeFade3D.h"

#if LUA_ENABLED
#include "View_Lua.h"
#endif

#include "Engine.h"  // for FORCE_LINK_CALL

static PolyphaseEngineAPI* sEngineAPI = nullptr;

static int OnLoad(PolyphaseEngineAPI* api)
{
    sEngineAPI = api;

    FORCE_LINK_CALL(ViewCursor);
    FORCE_LINK_CALL(EdgeFade3D);
    return 0;
}

static void OnUnload()
{
    sEngineAPI = nullptr;
}

static void Tick(float /*deltaTime*/)
{
}

static void RegisterTypes(void* /*nodeFactory*/)
{
}

static void RegisterScriptFuncs(lua_State* /*L*/)
{
#if LUA_ENABLED
    View_Lua::Bind();
#endif
}

#if EDITOR
static void RegisterEditorUI(EditorUIHooks* /*hooks*/, uint64_t /*hookId*/)
{
}
#endif

static int FillDesc(PolyphasePluginDesc* desc)
{
    desc->apiVersion = OCTAVE_PLUGIN_API_VERSION;
    desc->pluginName = "View Cursor and Edge Fade";
    desc->pluginVersion = "0.1.0";
    desc->OnLoad = OnLoad;
    desc->OnUnload = OnUnload;
    desc->Tick = Tick;
    desc->RegisterTypes = RegisterTypes;
    desc->RegisterScriptFuncs = RegisterScriptFuncs;
#if EDITOR
    desc->RegisterEditorUI = RegisterEditorUI;
#else
    desc->RegisterEditorUI = nullptr;
#endif
    desc->OnEditorPreInit = nullptr;
    desc->OnEditorReady = nullptr;
    return 0;
}

#if EDITOR
extern "C" OCTAVE_PLUGIN_API int PolyphasePlugin_GetDesc(PolyphasePluginDesc* desc)
{
    return FillDesc(desc);
}
#else
extern "C" int PolyphasePlugin_GetDesc_com_polyphase_xr_view(PolyphasePluginDesc* desc)
{
    return FillDesc(desc);
}
#endif
