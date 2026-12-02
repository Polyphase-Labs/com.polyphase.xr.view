#include "EdgeFade3D.h"

#include "Nodes/3D/Camera3d.h"
#include "Nodes/3D/Mesh3d.h"
#include "Assets/MaterialLite.h"
#include "World.h"
#include "Log.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#if LUA_ENABLED
#include "LuaBindings/Node_Lua.h"
#endif

FORCE_LINK_DEF(EdgeFade3D);

// A TextMesh3D sets its material's colour from its own Color every frame, so text is faded
// through TextMesh3D's Color instead. Its C++ functions are not exported to addons in editor
// builds, so these go through its Lua methods, which are.
static bool GetTextColor(Node* node, glm::vec4& out)
{
#if LUA_ENABLED
    lua_State* L = GetLua();
    const int top = lua_gettop(L);
    Node_Lua::Create(L, node);
    lua_getfield(L, -1, "GetColor");
    bool ok = false;
    if (lua_isfunction(L, -1))
    {
        lua_pushvalue(L, -2);
        if (lua_pcall(L, 1, 1, 0) == 0 && !lua_isnil(L, -1))
        {
            const char* keys[4] = { "x", "y", "z", "w" };
            for (int i = 0; i < 4; ++i)
            {
                lua_getfield(L, -1, keys[i]);
                out[i] = float(lua_tonumber(L, -1));
                lua_pop(L, 1);
            }
            ok = true;
        }
    }
    lua_settop(L, top);
    return ok;
#else
    return false;
#endif
}

static void SetTextColor(Node* node, const glm::vec4& color, bool translucent)
{
#if LUA_ENABLED
    lua_State* L = GetLua();
    const int top = lua_gettop(L);
    Node_Lua::Create(L, node);
    const int self = lua_gettop(L);
    lua_getfield(L, self, "SetColor");
    if (lua_isfunction(L, -1))
    {
        lua_pushvalue(L, self);
        lua_getglobal(L, "Vec");
        lua_pushnumber(L, color.r);
        lua_pushnumber(L, color.g);
        lua_pushnumber(L, color.b);
        lua_pushnumber(L, color.a);
        lua_call(L, 4, 1);
        lua_pcall(L, 2, 0, 0);
    }
    lua_settop(L, self);
    if (translucent)
    {
        lua_getfield(L, self, "SetBlendMode");
        if (lua_isfunction(L, -1))
        {
            lua_pushvalue(L, self);
            lua_pushinteger(L, lua_Integer(BlendMode::Translucent));
            lua_pcall(L, 2, 0, 0);
        }
    }
    lua_settop(L, top);
#endif
}
DEFINE_NODE(EdgeFade3D, Node3D);

EdgeFade3D::EdgeFade3D()
{
    mName = "Edge Fade";
}

EdgeFade3D::~EdgeFade3D()
{
}

const char* EdgeFade3D::GetTypeName() const
{
    return "EdgeFade3D";
}

void EdgeFade3D::GatherProperties(std::vector<Property>& outProps)
{
    Node3D::GatherProperties(outProps);

    SCOPED_CATEGORY("Edge Fade");

    outProps.push_back(Property(DatumType::Float, "Margin", this, &mMargin));
    outProps.push_back(Property(DatumType::Bool, "Use Opacity", this, &mUseOpacity));
    outProps.push_back(Property(DatumType::Bool, "Fade As One", this, &mFadeAsOne));
    outProps.push_back(Property(DatumType::Float, "Minimum", this, &mMinimum));
}

void EdgeFade3D::Start()
{
    Node3D::Start();
    mSaved.clear();
}

void EdgeFade3D::Stop()
{
    RestoreAll();
    Node3D::Stop();
}

void EdgeFade3D::Destroy()
{
    RestoreAll();
    Node3D::Destroy();
}

float EdgeFade3D::ComputeFactor(Camera3D* camera, glm::vec3 center, float radius, float margin)
{
    if (camera == nullptr)
    {
        return 1.0f;
    }

    const glm::vec4 view = camera->CalculateViewMatrix() * glm::vec4(center, 1.0f);
    const float depth = -view.z;
    if (depth <= camera->GetNearZ())
    {
        return 0.0f;
    }

    const float tanX = std::tan(glm::radians(camera->GetFieldOfViewX()) * 0.5f);
    const float tanY = std::tan(glm::radians(camera->GetFieldOfViewY()) * 0.5f);
    if (tanX <= 0.0f || tanY <= 0.0f)
    {
        return 1.0f;
    }

    // Where the sphere sits in the picture, -1 to 1 each way, and how far it reaches out.
    const float x = std::fabs(view.x / (depth * tanX));
    const float y = std::fabs(view.y / (depth * tanY));
    float reachX = radius / (depth * tanX);
    float reachY = radius / (depth * tanY);

    // Something bigger than the view can never fit, so judge it by its middle.
    if (reachX > 0.9f || reachY > 0.9f)
    {
        reachX = 0.0f;
        reachY = 0.0f;
    }

    const float edge = std::max(x + reachX, y + reachY);
    const float m = std::max(margin, 0.001f);
    float t = glm::clamp((1.0f - edge) / m, 0.0f, 1.0f);
    t = t * t * (3.0f - 2.0f * t);
    return t;
}

void EdgeFade3D::Apply(Node* node, Saved& saved, float factor)
{
    if (!saved.mUsable)
    {
        return;
    }

    if (saved.mIsText)
    {
        glm::vec4 current;
        if (saved.mFactor >= 0.0f && GetTextColor(node, current) && current != saved.mWrittenColor)
        {
            saved.mColor = current;
            saved.mFactor = -1.0f;
        }
        if (saved.mFactor >= 0.0f && std::fabs(saved.mFactor - factor) < 0.002f)
        {
            return;
        }
        saved.mFactor = factor;
        const glm::vec4 color = mUseOpacity
            ? glm::vec4(glm::vec3(saved.mColor), saved.mColor.a * factor)
            : glm::vec4(glm::vec3(saved.mColor) * factor, saved.mColor.a);
        SetTextColor(node, color, mUseOpacity);
        GetTextColor(node, saved.mWrittenColor);
        return;
    }

    Mesh3D* mesh = static_cast<Mesh3D*>(node);
    Material* material = mesh->GetMaterial();
    if (material == nullptr || !material->IsLite())
    {
        return;
    }
    MaterialLite* lite = static_cast<MaterialLite*>(material);

    // A script that changed the colour since the last fade (a hover highlight, say) has set a
    // new resting colour. Take it as the one to fade from.
    if (saved.mFactor >= 0.0f)
    {
        if (!mUseOpacity && lite->GetColor() != saved.mWrittenColor)
        {
            saved.mColor = lite->GetColor();
            saved.mFactor = -1.0f;
        }
        else if (mUseOpacity && lite->GetOpacity() != saved.mWrittenOpacity)
        {
            saved.mOpacity = lite->GetOpacity();
            saved.mFactor = -1.0f;
        }
    }

    if (saved.mFactor >= 0.0f && std::fabs(saved.mFactor - factor) < 0.002f)
    {
        return;
    }
    saved.mFactor = factor;

    if (mUseOpacity)
    {
        lite->SetBlendMode(BlendMode::Translucent);
        lite->SetOpacity(saved.mOpacity * factor);
        saved.mWrittenOpacity = lite->GetOpacity();
    }
    else
    {
        lite->SetColor(glm::vec4(glm::vec3(saved.mColor) * factor, saved.mColor.a));
        saved.mWrittenColor = lite->GetColor();
    }
}

void EdgeFade3D::RestoreAll()
{
    for (auto& entry : mSaved)
    {
        Saved& saved = entry.second;
        if (!saved.mUsable || saved.mFactor < 0.0f)
        {
            continue;
        }

        // Only touch nodes that are still under this one; anything else may be gone.
        bool stillHere = false;
        Node* target = entry.first;
        Traverse([&](Node* node) -> bool
        {
            if (node == target)
            {
                stillHere = true;
            }
            return !stillHere;
        });
        if (!stillHere || target->IsDestroyed())
        {
            continue;
        }

        if (saved.mIsText)
        {
            SetTextColor(target, saved.mColor, false);
            continue;
        }

        Material* material = static_cast<Mesh3D*>(target)->GetMaterial();
        if (material != nullptr && material->IsLite())
        {
            MaterialLite* lite = static_cast<MaterialLite*>(material);
            lite->SetColor(saved.mColor);
            lite->SetOpacity(saved.mOpacity);
            lite->SetBlendMode(BlendMode(saved.mBlendMode));
        }
    }
    mSaved.clear();
}

void EdgeFade3D::Tick(float deltaTime)
{
    Node3D::Tick(deltaTime);

    World* world = GetWorld();
    Camera3D* camera = (world != nullptr) ? world->GetActiveCamera() : nullptr;
    if (camera == nullptr)
    {
        return;
    }

    struct Item
    {
        Node* mNode;
        float mFactor;
    };
    std::vector<Item> items;
    float lowest = 1.0f;

    Traverse([&](Node* node) -> bool
    {
        if (node == this || node->IsDestroyed())
        {
            return true;
        }

        Mesh3D* mesh = node->As<Mesh3D>();
        if (mesh == nullptr)
        {
            return true;
        }

        auto found = mSaved.find(node);
        if (found == mSaved.end())
        {
            // First time this mesh is seen: give it a material of its own so the fade does
            // not reach other meshes that share the original, and remember how it looked.
            Saved saved;
            if (strcmp(node->GetTypeName(), "TextMesh") == 0)
            {
                // Faded through its own Color (see GetTextColor). A copy of its material would
                // lose the font. Checked by name: TextMesh3D's type id is not exported to addons.
                saved.mIsText = GetTextColor(node, saved.mColor);
                saved.mUsable = saved.mIsText;
            }
            else
            {
                // Keep a material a script already gave this mesh, so the script can go on
                // changing it.
                Material* material = mesh->GetMaterialOverride();
                if (material == nullptr || !material->IsLite())
                {
                    material = mesh->InstantiateMaterial();
                }
                if (material != nullptr && material->IsLite())
                {
                    MaterialLite* lite = static_cast<MaterialLite*>(material);
                    saved.mColor = lite->GetColor();
                    saved.mOpacity = lite->GetOpacity();
                    saved.mBlendMode = uint8_t(lite->GetBlendMode());
                    saved.mUsable = true;
                }
                else
                {
                    LogWarning("[View] Edge Fade cannot fade %s: its material is not a MaterialLite", node->GetName().c_str());
                }
            }
            found = mSaved.emplace(node, saved).first;
        }

        const Bounds bounds = mesh->GetBounds();
        const float factor = ComputeFactor(camera, bounds.mCenter, bounds.mRadius, mMargin);
        items.push_back({ node, factor });
        lowest = std::min(lowest, factor);
        return true;
    });

    for (const Item& item : items)
    {
        float factor = mFadeAsOne ? lowest : item.mFactor;
        factor = std::max(factor, glm::clamp(mMinimum, 0.0f, 1.0f));
        Apply(item.mNode, mSaved[item.mNode], factor);
    }

    // Forget meshes that have left, so a new node that reuses the address starts fresh.
    if (mSaved.size() != items.size())
    {
        for (auto it = mSaved.begin(); it != mSaved.end();)
        {
            const bool present = std::any_of(items.begin(), items.end(),
                [&](const Item& item) { return item.mNode == it->first; });
            it = present ? std::next(it) : mSaved.erase(it);
        }
    }
}
