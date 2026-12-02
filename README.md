# View Cursor and Edge Fade for Polyphase

Two things that head-worn displays need and that work the same with any glasses,
or none:

- **ViewCursor** puts a cursor in the middle of the view. Look at a widget or a
  3D node and it gets `OnViewEntered`, `OnViewExited` and `OnViewClicked`.
- **EdgeFade3D** fades meshes out as they near the edge of the view and back in
  as they come back, so a HUD never gets cut off hard by a small field of view.

Tested with an XREAL 1S on a Pixel 10 Pro XL, and in the editor on Windows. Works
with the `com.polyphase.xr.xreal` head tracking, or with any camera you turn
some other way.

## Install

Copy this folder into your project's `Packages/` folder, then run
**Tools > Addons > Reload Native Addons** in the editor.

## Looking at things

1. Add a `ViewCursor` widget as the last child of your UI canvas, so it draws on
   top.
2. Give the things you want to look at a script with any of these functions:

```lua
function Door:OnViewEntered()
    self:GetMaterial():SetColor(Vec(1, 1, 0.5, 1))
end

function Door:OnViewExited()
    self:GetMaterial():SetColor(Vec(1, 1, 1, 1))
end

function Door:OnViewClicked()
    self:Open()
end
```

That works on 3D nodes and on widgets. A 3D node needs collision for the cursor
to find it. Looking at a child mesh counts as looking at the nearest parent that
has the functions.

Buttons need nothing: looking at one selects it and a click presses it.

If a node already has a script you would rather not touch, tag it `ViewTarget`
instead and listen for its `ViewEntered`, `ViewExited` and `ViewClicked`
signals from somewhere else:

```lua
door:AddTag("ViewTarget")
door:ConnectSignal("ViewClicked", self, function() self:OpenDoor() end)
```

### Clicking

- Look at the same thing for **Dwell Seconds** (1 by default, 0 turns it off).
  The cursor closes in while it counts down.
- Enter, Space or a gamepad's A button.
- `View.Click()` from Lua, for anything else: a pinch from the MediaPipe addon,
  a Bluetooth ring, a phone tap.

### Pointing with something else

The head is the default pointer. Anything that can give a ray each frame can
take over: a tracked hand, a controller with a pose, a laser pointer prop.

```lua
View.SetPointer(origin, direction)   -- call every frame while pointing
```

The cursor follows the ray and moves on screen to match. When the calls stop,
it goes back to the head a quarter of a second later. Looking-to-click is off
while something else points, since it usually brings its own click (a pinch, a
trigger). Tick **Dwell While Pointing** to keep it.

The MediaPipe addon (`com.polyphase.vision.mediapipe`) has a `HandPointer`
script that does this with your hand through the glasses' camera.

### Head-locked UI

Widgets are drawn in screen space, so on glasses they move with your head and
sit still under the cursor. You cannot look at one. For menus on glasses, build
them from 3D nodes placed in the world, as the demo in the docs does. Widget
targets are for setups where the view and the UI do not move together.

## Fading at the edge

Put your HUD meshes under an `EdgeFade3D` node. That is all.

On glasses black is see-through, so by default the fade darkens towards black
and needs no transparency. Tick **Use Opacity** to lower opacity instead, for a
scene that is not black.

| Property | What it does |
|---|---|
| Margin | How much of the view, from the edge in, things fade over. 0.25 is a quarter of the way to the middle. |
| Use Opacity | Fade by opacity instead of towards black. |
| Fade As One | Fade every mesh under the node together, by the one nearest the edge. Good for a panel made of several meshes. |
| Minimum | Never fade below this. |

Scripts can keep changing a faded mesh's colour, for a hover highlight say. The
fade picks up the new colour.

## More

- [Documentation/01-ViewCursor.md](Documentation/01-ViewCursor.md)
- [Documentation/02-EdgeFade.md](Documentation/02-EdgeFade.md)
- [Documentation/03-LuaAPI.md](Documentation/03-LuaAPI.md)
