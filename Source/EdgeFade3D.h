#pragma once

#include "Nodes/3D/Node3d.h"

#include <unordered_map>
#include <vector>

class Node;

// Fades the meshes under it as they reach the edge of the view, and back in as they come
// back. Head-worn displays have a small field of view, and a HUD that is cut off by the edge
// of the picture is hard to read and tiring to look at. A fade tells you something is there
// without the hard edge.
//
// Put your 3D HUD (StaticMesh3D, SkeletalMesh3D, InstancedMesh3D, TextMesh3D) under this
// node. Nothing has to change on the meshes themselves.
//
// Darken (the default) scales the colour towards black. On glasses black is see-through, so
// this is a fade out, and it needs no transparency. Opacity switches the materials to
// Translucent and lowers their opacity instead, which also works over a scene that is not
// black.
class EdgeFade3D : public Node3D
{
public:
    DECLARE_NODE(EdgeFade3D, Node3D);

    EdgeFade3D();
    virtual ~EdgeFade3D();

    virtual const char* GetTypeName() const override;
    virtual void GatherProperties(std::vector<Property>& outProps) override;

    virtual void Start() override;
    virtual void Stop() override;
    virtual void Destroy() override;
    virtual void Tick(float deltaTime) override;

    // How visible a sphere is, 0 to 1, for a camera: 1 well inside the view, 0 at the edge or
    // behind. Also used by the Lua EdgeFade.GetFactor().
    static float ComputeFactor(class Camera3D* camera, glm::vec3 center, float radius, float margin);

    float GetMargin() const { return mMargin; }

protected:
    struct Saved
    {
        glm::vec4 mColor = {1.0f, 1.0f, 1.0f, 1.0f};
        float mOpacity = 1.0f;
        uint8_t mBlendMode = 0;
        bool mUsable = false;
        bool mIsText = false;
        float mFactor = -1.0f;
        glm::vec4 mWrittenColor = {};   // what this node last wrote, to spot changes made by scripts
        float mWrittenOpacity = -1.0f;
    };

    void Apply(Node* node, Saved& saved, float factor);
    void RestoreAll();

    float mMargin = 0.25f;          // fraction of the half view over which things fade
    bool mUseOpacity = false;       // false darkens towards black instead
    bool mFadeAsOne = false;        // fade everything by the one that is closest to the edge
    float mMinimum = 0.0f;          // never fade below this

    std::unordered_map<Node*, Saved> mSaved;
};
