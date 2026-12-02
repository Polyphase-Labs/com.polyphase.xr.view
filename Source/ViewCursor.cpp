#include "ViewCursor.h"

#include "Nodes/Widgets/Button.h"
#include "Nodes/3D/Camera3d.h"
#include "Nodes/3D/Primitive3d.h"
#include "Input/Input.h"
#include "LuaBindings/Node_Lua.h"
#include "Engine.h"
#include "World.h"
#include "Log.h"

#include <algorithm>
#include <cmath>

FORCE_LINK_DEF(ViewCursor);
DEFINE_NODE(ViewCursor, Quad);

ViewCursor* ViewCursor::sActive = nullptr;

ViewCursor::ViewCursor()
{
    mName = "View Cursor";
}

ViewCursor::~ViewCursor()
{
    if (sActive == this)
    {
        sActive = nullptr;
    }
}

const char* ViewCursor::GetTypeName() const
{
    return "ViewCursor";
}

void ViewCursor::GatherProperties(std::vector<Property>& outProps)
{
    Quad::GatherProperties(outProps);

    SCOPED_CATEGORY("View Cursor");

    outProps.push_back(Property(DatumType::Float, "Dwell Seconds", this, &mDwellSeconds));
    outProps.push_back(Property(DatumType::Bool, "Dwell While Pointing", this, &mDwellWhilePointing));
    outProps.push_back(Property(DatumType::Bool, "Click Keys", this, &mClickKeys));
    outProps.push_back(Property(DatumType::Bool, "Widgets", this, &mWidgets));
    outProps.push_back(Property(DatumType::Bool, "3D Nodes", this, &mNodes));
    outProps.push_back(Property(DatumType::Float, "Max Distance", this, &mMaxDistance));
    outProps.push_back(Property(DatumType::Integer, "Collision Mask", this, &mCollisionMask));
    outProps.push_back(Property(DatumType::Float, "Cursor Size", this, &mSize));
    outProps.push_back(Property(DatumType::Float, "Hover Size", this, &mHoverSize));
    outProps.push_back(Property(DatumType::Color, "Rest Color", this, &mRestColor));
    outProps.push_back(Property(DatumType::Color, "Hover Color", this, &mHoverColor));
    outProps.push_back(Property(DatumType::Color, "Click Color", this, &mClickColor));
}

ViewCursor* ViewCursor::GetActive()
{
    return sActive;
}

void ViewCursor::Start()
{
    Quad::Start();
    sActive = this;

    SetAnchorMode(AnchorMode::Mid);
    SetDimensions(mSize, mSize);
    SetPosition(-mSize * 0.5f, -mSize * 0.5f);
    SetCornerRadius(mSize * 0.5f);
    SetColor(mRestColor);
}

void ViewCursor::Stop()
{
    SetTarget(nullptr);
    if (sActive == this)
    {
        sActive = nullptr;
    }
    Quad::Stop();
}

void ViewCursor::Destroy()
{
    if (sActive == this)
    {
        sActive = nullptr;
    }
    Quad::Destroy();
}

// The script calls go straight through Lua: Script's own helpers are not exported to addons
// in editor builds. This does what Script::HasFunction and Script::CallFunction do.
static bool HasScriptFunction(Node* node, const char* name)
{
#if LUA_ENABLED
    if (node->GetScript() == nullptr)
    {
        return false;
    }
    lua_State* L = GetLua();
    Node_Lua::Create(L, node);
    lua_getfield(L, -1, name);
    const bool found = lua_isfunction(L, -1);
    lua_pop(L, 2);
    return found;
#else
    return false;
#endif
}

static void CallScriptFunction(Node* node, const char* name)
{
#if LUA_ENABLED
    lua_State* L = GetLua();
    Node_Lua::Create(L, node);
    lua_getfield(L, -1, name);
    if (lua_isfunction(L, -1))
    {
        lua_pushvalue(L, -2);
        if (lua_pcall(L, 1, 0, 0) != 0)
        {
            LogError("[View] %s:%s failed: %s", node->GetName().c_str(), name, lua_tostring(L, -1));
            lua_pop(L, 1);
        }
        lua_pop(L, 1);
    }
    else
    {
        lua_pop(L, 2);
    }
#endif
}

bool ViewCursor::IsTarget(Node* node)
{
    if (node == nullptr || node->IsDestroyed())
    {
        return false;
    }
    if (node->As<Button>() != nullptr || node->HasTag("ViewTarget"))
    {
        return true;
    }
    return HasScriptFunction(node, "OnViewEntered") ||
           HasScriptFunction(node, "OnViewExited") ||
           HasScriptFunction(node, "OnViewClicked");
}

void ViewCursor::Fire(Node* node, const char* function, const char* signal)
{
    if (node == nullptr || node->IsDestroyed())
    {
        return;
    }
    if (node->GetScript() != nullptr)
    {
        CallScriptFunction(node, function);
    }
    if (!node->IsDestroyed())
    {
        node->EmitSignal(signal, {});
    }
}

Node* ViewCursor::FindWidgetTarget(float x, float y)
{
    World* world = GetWorld();
    Node* root = (world != nullptr) ? world->GetRootNode() : nullptr;
    if (root == nullptr)
    {
        return nullptr;
    }

    // The last widget in the tree that is under the cursor is the one drawn on top.
    Node* found = nullptr;
    root->Traverse([&](Node* node) -> bool
    {
        if (node == this || node->IsDestroyed() || !node->IsVisible())
        {
            return false;
        }
        Widget* widget = node->As<Widget>();
        if (widget != nullptr &&
            widget->ContainsPoint(int32_t(x), int32_t(y)) &&
            IsTarget(widget))
        {
            found = widget;
        }
        return true;
    });
    return found;
}

Node* ViewCursor::FindNodeTarget(const glm::vec3& start, const glm::vec3& direction)
{
    mHasHit = false;
    World* world = GetWorld();
    if (world == nullptr)
    {
        return nullptr;
    }

    const glm::vec3 end = start + direction * mMaxDistance;
    RayTestResult result;
    world->RayTest(start, end, uint8_t(mCollisionMask & 0xFF), result);
    if (result.mHitNode == nullptr)
    {
        return nullptr;
    }
    mHasHit = true;
    mHitPosition = result.mHitPosition;

    for (Node* node = result.mHitNode; node != nullptr; node = node->GetParent())
    {
        if (IsTarget(node))
        {
            return node;
        }
    }
    return nullptr;
}

bool ViewCursor::ProjectToScreen(const glm::vec3& worldPos, glm::vec2& outScreen)
{
    World* world = GetWorld();
    Camera3D* camera = (world != nullptr) ? world->GetActiveCamera() : nullptr;
    if (camera == nullptr)
    {
        return false;
    }
    const glm::vec4 view = camera->CalculateViewMatrix() * glm::vec4(worldPos, 1.0f);
    const float depth = -view.z;
    const float tanX = std::tan(glm::radians(camera->GetFieldOfViewX()) * 0.5f);
    const float tanY = std::tan(glm::radians(camera->GetFieldOfViewY()) * 0.5f);
    if (depth <= 0.0001f || tanX <= 0.0f || tanY <= 0.0f)
    {
        return false;
    }
    // The UI is laid out over the whole window, and in stereo each eye shows that same layout.
    const EngineState* state = GetEngineState();
    const float ndcX = view.x / (depth * tanX);
    const float ndcY = view.y / (depth * tanY);
    outScreen.x = (ndcX + 1.0f) * 0.5f * float(state->mWindowWidth);
    outScreen.y = (1.0f - ndcY) * 0.5f * float(state->mWindowHeight);
    return true;
}

void ViewCursor::SetPointer(const glm::vec3& origin, const glm::vec3& direction)
{
    const float length = glm::length(direction);
    if (length < 0.0001f)
    {
        return;
    }
    mPointerOrigin = origin;
    mPointerDirection = direction / length;
    mPointerAge = 0.0f;
}

void ViewCursor::ClearPointer()
{
    mPointerAge = 1000.0f;
}

void ViewCursor::SetTarget(Node* target)
{
    Node* old = mTarget.Get();
    if (old == target)
    {
        return;
    }

    mTarget = ResolveWeakPtr<Node>(target);
    mDwell = 0.0f;
    mDwellDone = false;

    if (old != nullptr && !old->IsDestroyed())
    {
        if (Button* button = old->As<Button>())
        {
            if (Button::GetSelectedButton() == button)
            {
                Button::SetSelectedButton(nullptr);
            }
        }
        Fire(old, "OnViewExited", "ViewExited");
    }

    if (target != nullptr && !target->IsDestroyed())
    {
        if (Button* button = target->As<Button>())
        {
            Button::SetSelectedButton(button);
        }
        Fire(target, "OnViewEntered", "ViewEntered");
    }
}

void ViewCursor::Click()
{
    Node* target = mTarget.Get();
    if (target == nullptr || target->IsDestroyed())
    {
        return;
    }

    mFlash = 0.2f;
    mDwellDone = true;

    if (Button* button = target->As<Button>())
    {
        button->Activate();
    }
    if (!target->IsDestroyed())
    {
        Fire(target, "OnViewClicked", "ViewClicked");
    }
}

Node* ViewCursor::GetTarget() const
{
    return mTarget.Get();
}

float ViewCursor::GetDwellProgress() const
{
    if (mDwellSeconds <= 0.0f || mTarget.Get() == nullptr)
    {
        return 0.0f;
    }
    return glm::clamp(mDwell / mDwellSeconds, 0.0f, 1.0f);
}

void ViewCursor::SetPaused(bool paused)
{
    mPaused = paused;
    if (paused)
    {
        SetTarget(nullptr);
    }
}

void ViewCursor::UpdateLook(float deltaTime)
{
    Node* target = nullptr;

    const EngineState* state = GetEngineState();
    mScreenPosition = glm::vec2(float(state->mWindowWidth) * 0.5f, float(state->mWindowHeight) * 0.5f);

    World* world = GetWorld();
    Camera3D* camera = (world != nullptr) ? world->GetActiveCamera() : nullptr;
    const bool pointing = IsPointing();

    if (!mPaused && camera != nullptr)
    {
        glm::vec3 start = camera->GetWorldPosition();
        glm::vec3 direction = camera->GetForwardVector();
        if (pointing)
        {
            start = mPointerOrigin;
            direction = mPointerDirection;
            glm::vec2 screen;
            if (ProjectToScreen(start + direction, screen))
            {
                mScreenPosition = screen;
            }
        }

        // Widgets draw over the scene, so they win.
        if (mWidgets)
        {
            target = FindWidgetTarget(mScreenPosition.x, mScreenPosition.y);
        }
        if (target == nullptr && mNodes)
        {
            target = FindNodeTarget(start, direction);
        }
    }

    SetTarget(target);

    target = mTarget.Get();
    if (target == nullptr)
    {
        return;
    }

    mDwell += deltaTime;
    const bool dwell = mDwellSeconds > 0.0f && (!pointing || mDwellWhilePointing);
    if (dwell && !mDwellDone && mDwell >= mDwellSeconds)
    {
        Click();
        target = mTarget.Get();
    }

    // A Button already clicks itself on Enter, Space and A once it is selected.
    if (mClickKeys && target != nullptr && target->As<Button>() == nullptr)
    {
        bool pressed = INP_IsKeyJustDown(POLYPHASE_KEY_ENTER) || INP_IsKeyJustDown(POLYPHASE_KEY_SPACE);
        for (int32_t i = 0; i < INPUT_MAX_GAMEPADS && !pressed; ++i)
        {
            pressed = INP_IsGamepadButtonJustDown(GAMEPAD_A, i);
        }
        if (pressed)
        {
            Click();
        }
    }
}

void ViewCursor::Tick(float deltaTime)
{
    Quad::Tick(deltaTime);

    mPointerAge += deltaTime;
    UpdateLook(deltaTime);

    // The look of the cursor: small at rest, bigger over something, closing in while
    // looking-to-click counts down, and a flash on a click.
    const bool over = mTarget.Get() != nullptr;
    float size = over ? mHoverSize : mSize;
    glm::vec4 color = over ? mHoverColor : mRestColor;
    const bool dwell = mDwellSeconds > 0.0f && (!IsPointing() || mDwellWhilePointing);
    if (over && dwell && !mDwellDone)
    {
        const float t = GetDwellProgress();
        size = glm::mix(mHoverSize, mSize, t);
        color = glm::mix(mHoverColor, mClickColor, t);
    }
    if (mFlash > 0.0f)
    {
        mFlash -= deltaTime;
        color = mClickColor;
        size = mHoverSize * 1.3f;
    }

    // Anchored to the middle of the screen, so the offset is from the middle.
    const EngineState* state = GetEngineState();
    const glm::vec2 offset = mScreenPosition - glm::vec2(float(state->mWindowWidth), float(state->mWindowHeight)) * 0.5f;
    SetDimensions(size, size);
    SetPosition(offset.x - size * 0.5f, offset.y - size * 0.5f);
    SetCornerRadius(size * 0.5f);
    SetColor(color);
}
