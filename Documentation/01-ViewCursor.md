# View cursor

`ViewCursor` is a widget that sits in the middle of the view. Each frame it finds
what is under it and tells that node.

## Setting it up

Add a `ViewCursor` as the last child of your UI canvas. It centres itself and
draws as a dot, so it needs no layout.

| Property | Default | What it does |
|---|---|---|
| Dwell Seconds | 1 | Look at the same thing this long to click it. 0 turns it off. |
| Dwell While Pointing | off | Keep looking-to-click while something else points. |
| Click Keys | on | Enter, Space and gamepad A click. |
| Widgets | on | Look for widgets under the cursor. |
| 3D Nodes | on | Look for 3D nodes along the view. |
| Max Distance | 100 | How far into the scene to look. |
| Collision Mask | 255 | Which collision groups count. |
| Cursor Size | 12 | The dot in pixels, at rest. |
| Hover Size | 26 | The dot over something you can click. |
| Rest Color, Hover Color, Click Color | | The dot's colours. While looking-to-click counts down it shrinks from Hover Size and turns from Hover Color to Click Color. |

## What counts as a target

A node is a target if any of these is true:

- its script has `OnViewEntered`, `OnViewExited` or `OnViewClicked`
- it has the tag `ViewTarget`
- it is a `Button`

Widgets are checked first, since they draw on top. The last widget in the tree
under the cursor wins. If no widget is a target, the cursor casts a ray from the
active camera straight ahead. A hit on a mesh counts as a hit on the nearest
node, from the mesh upwards, that is a target. So you can put the script on the
parent of a group of meshes.

3D targets need collision. A `StaticMesh3D` with collision on works; so does a
`Box3D` or `Sphere3D` you hide inside something.

## Events

On the node's script:

| Function | When |
|---|---|
| `OnViewEntered()` | The cursor moved onto it. |
| `OnViewExited()` | The cursor moved off it, or it stopped being a target. |
| `OnViewClicked()` | A click while it was under the cursor. |

The node also emits the signals `ViewEntered`, `ViewExited` and `ViewClicked`.
These are the way in for a node whose script you cannot change: tag it
`ViewTarget` and connect from another script.

```lua
function Menu:Start()
    for _, item in ipairs(self.items) do
        item:AddTag("ViewTarget")
        item:ConnectSignal("ViewClicked", self, function()
            self:Pick(item)
        end)
    end
end
```

## Buttons

Looking at a `Button` selects it, the same as moving onto it with a gamepad, so
its hovered look shows. A click activates it. Buttons already click on Enter,
Space and A once they are selected, so the cursor leaves those to the button.

## One click per look

Looking-to-click fires once. Look away and back to click again. Keys and
`View.Click()` click every time.

## Pointing with something else

`View.SetPointer(origin, direction)` points along a ray instead of the view. Call
it every frame. The cursor moves to where the ray crosses the screen, widgets are
found at that spot, and 3D nodes along the ray. A pointer that has not been set
for a quarter of a second has gone, and the head takes over again.
`View.ClearPointer()` hands back straight away, and `View.IsPointing()` says
which is in use.

Point from the eye, not from the hand, when the pointer is a tracked hand seen
through the glasses: a ray from the camera through the fingertip lands on what
you see the fingertip over.

## Head-locked UI

On glasses, the UI moves with your head, so a widget never moves relative to the
cursor. You cannot look at one, only at whatever is in the middle of the screen.
Make menus out of 3D nodes placed in the world. A row of flat `StaticMesh3D`
panels with `TextMesh3D` labels, under an `EdgeFade3D`, works well.
