#pragma once

#include "Nodes/Widgets/Quad.h"

#include <vector>

// A cursor fixed to the middle of the view. Whatever you look at gets events:
//
//   OnViewEntered()   the cursor moved onto it
//   OnViewExited()    the cursor moved off it
//   OnViewClicked()   it was clicked while under the cursor
//
// Define any of these in the script of a widget or a 3D node and that node becomes something
// you can look at. A node tagged "ViewTarget" counts too, and gets ViewEntered, ViewExited and
// ViewClicked signals that other scripts can connect to. Buttons work with no script at all:
// looking at one selects it and a click activates it.
//
// A 3D node needs collision for the cursor to find it. Looking at any part of a node counts
// as looking at the nearest node above it that has the functions or the tag.
//
// A click comes from looking at the same thing for Dwell Seconds, from Enter, Space or a
// gamepad's A button, or from Lua: View.Click().
//
// Something else can point instead of the head: call SetPointer (View.SetPointer from Lua)
// every frame with a ray, from a tracked hand say. The cursor follows that ray and moves on
// screen to match. Stop calling it, or call ClearPointer, and the cursor goes back to the
// middle of the view.
//
// The node draws itself as the round cursor. Keep it last in the UI so it draws on top.
class ViewCursor : public Quad
{
public:
    DECLARE_NODE(ViewCursor, Quad);

    ViewCursor();
    virtual ~ViewCursor();

    virtual const char* GetTypeName() const override;
    virtual void GatherProperties(std::vector<Property>& outProps) override;

    virtual void Start() override;
    virtual void Stop() override;
    virtual void Destroy() override;
    virtual void Tick(float deltaTime) override;

    void Click();
    Node* GetTarget() const;
    float GetDwellProgress() const;
    bool HasHit() const { return mHasHit; }
    glm::vec3 GetHitPosition() const { return mHitPosition; }
    void SetPaused(bool paused);
    bool IsPaused() const { return mPaused; }

    // Point along this ray instead of the view. Lasts a moment, so call it every frame.
    void SetPointer(const glm::vec3& origin, const glm::vec3& direction);
    void ClearPointer();
    bool IsPointing() const { return mPointerAge < kPointerLifetime; }
    glm::vec2 GetScreenPosition() const { return mScreenPosition; }

    static ViewCursor* GetActive();

protected:
    Node* FindWidgetTarget(float x, float y);
    Node* FindNodeTarget(const glm::vec3& start, const glm::vec3& direction);
    bool ProjectToScreen(const glm::vec3& worldPos, glm::vec2& outScreen);
    void SetTarget(Node* target);
    void UpdateLook(float deltaTime);

    static bool IsTarget(Node* node);
    static void Fire(Node* node, const char* function, const char* signal);

    static constexpr float kPointerLifetime = 0.25f;

    float mDwellSeconds = 1.0f;     // 0 turns looking-to-click off
    bool mDwellWhilePointing = false; // a pointer usually brings its own click, a pinch say
    bool mClickKeys = true;         // Enter, Space and gamepad A click
    bool mWidgets = true;
    bool mNodes = true;
    float mMaxDistance = 100.0f;
    int32_t mCollisionMask = 0xFF;
    float mSize = 12.0f;            // the cursor in pixels, resting and over something
    float mHoverSize = 26.0f;
    glm::vec4 mRestColor = { 1.0f, 1.0f, 1.0f, 0.6f };
    glm::vec4 mHoverColor = { 0.3f, 0.9f, 1.0f, 1.0f };
    glm::vec4 mClickColor = { 0.3f, 1.0f, 0.4f, 1.0f };

    WeakPtr<Node> mTarget;
    float mDwell = 0.0f;
    bool mDwellDone = false;
    float mFlash = 0.0f;
    bool mPaused = false;
    bool mHasHit = false;
    glm::vec3 mHitPosition = {};

    glm::vec3 mPointerOrigin = {};
    glm::vec3 mPointerDirection = { 0.0f, 0.0f, -1.0f };
    float mPointerAge = 1000.0f;
    glm::vec2 mScreenPosition = {};

    static ViewCursor* sActive;
};
