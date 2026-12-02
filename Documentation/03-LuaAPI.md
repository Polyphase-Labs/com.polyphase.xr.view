# Lua

## The View table

These work on the `ViewCursor` in the running scene. With no cursor they do
nothing and return nil, 0 or false.

| Function | Returns |
|---|---|
| `View.GetTarget()` | The node under the cursor, or nil. |
| `View.Click()` | Clicks whatever is under the cursor. |
| `View.IsOver()` | True while the cursor is over a target. |
| `View.GetDwellProgress()` | 0 to 1 while looking-to-click counts down. |
| `View.GetHitPosition()` | Where the cursor's ray meets the 3D scene, as a Vec, or nil. It is set for any hit, target or not. |
| `View.SetPaused(paused)` | Stops looking for targets, and leaves the current one. |
| `View.SetPointer(origin, direction)` | Point along this ray instead of the view. Call it every frame; it lasts a quarter of a second. |
| `View.ClearPointer()` | Go back to the view straight away. |
| `View.IsPointing()` | True while something else is pointing. |
| `View.GetEdgeFactor(position, radius, margin)` | How visible a sphere is, from 0 at the edge of the view to 1. Radius and margin are optional (0 and 0.25). Needs only a camera, no cursor. |

## Events

Define these on the script of anything you want to be able to look at:

```lua
function Thing:OnViewEntered() end
function Thing:OnViewExited() end
function Thing:OnViewClicked() end
```

The same moments are sent as signals, `ViewEntered`, `ViewExited` and
`ViewClicked`, with no arguments.

## Clicking with something else

`View.Click()` is the way to add other inputs. A Bluetooth ring that shows up as
a gamepad already works through the A button. For anything else:

```lua
function Clicker:Tick(deltaTime)
    if Input.IsTouchDown(0) and not self.wasDown then
        View.Click()
    end
    self.wasDown = Input.IsTouchDown(0)
end
```

## Example: a world menu

From the XREAL demo. Buttons are flat cubes in front of the player, tagged
`ViewTarget`, and one script listens to all of them.

```lua
local panel = self.menu:CreateChild("StaticMesh3D")
panel:SetStaticMesh(LoadAsset("SM_Cube"))
panel:SetPosition(Vec(0, -0.35, -2.0))
panel:SetScale(Vec(0.18, 0.08, 0.01))
panel:EnableCollision(true)
panel:AddTag("ViewTarget")

panel:ConnectSignal("ViewEntered", self, function() material:SetColor(HOVER) end)
panel:ConnectSignal("ViewExited", self, function() material:SetColor(NORMAL) end)
panel:ConnectSignal("ViewClicked", self, function() self:SetMode("Hands") end)
```

Put `self.menu` under an `EdgeFade3D` and the buttons fade at the edge of the
view too.
