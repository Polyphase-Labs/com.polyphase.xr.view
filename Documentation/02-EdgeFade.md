# Edge fade

Glasses have a small field of view. Something that slides past the edge of it
gets cut off in a straight line, which looks broken and is tiring to look at.
`EdgeFade3D` fades things out before they reach the edge.

## Using it

Put the meshes to fade under an `EdgeFade3D`. They can be anywhere below it,
nested as deep as you like. It handles `StaticMesh3D`, `SkeletalMesh3D`,
`InstancedMesh3D` and `TextMesh3D`.

The fade runs while playing, against the active camera.

## How visible something is

Each mesh is judged by its bounding sphere. The fade starts when the sphere's
edge comes within **Margin** of the edge of the view and reaches nothing when it
touches the edge. Margin is a fraction of the distance from the edge to the
middle, so 0.25 starts fading a quarter of the way in.

Something larger than the view is judged by its middle instead, or it would
never show.

Something behind the camera is faded out completely.

## Darken or opacity

**Darken** (the default) scales the colour towards black. On glasses, black is
see-through, so on glasses this is a fade out. It keeps materials opaque, which
is cheaper and avoids sorting problems with transparency. In the editor, use a
black background to see it the way the glasses will.

**Use Opacity** switches the materials to Translucent and lowers their opacity.
Use it when the scene behind is not black.

## Materials

The first time it sees a mesh, the node gives it a material of its own, a copy
of the one it had, so the fade does not reach other meshes that share the
original. If a script already gave the mesh its own material, that one is kept
and used.

Text is faded through its Color, since a copy of its material would lose the
font.

Only `MaterialLite` materials can be faded. A mesh with another kind is left
alone and a warning is logged once.

## Changing colours while fading

A script can go on changing a faded mesh's colour (a hover highlight, a damage
flash). The fade notices the change and fades from the new colour.

When the scene stops, or the node is destroyed, every mesh gets its colour back.

## From Lua

`View.GetEdgeFactor(position, radius, margin)` gives the same 0 to 1 the node
uses, for a sphere at `position`. Use it to fade something the node cannot, a
particle system's spawn rate or a sound's volume.

```lua
local f = View.GetEdgeFactor(self:GetWorldPosition(), 0.3)
self.sound:SetVolume(f)
```
