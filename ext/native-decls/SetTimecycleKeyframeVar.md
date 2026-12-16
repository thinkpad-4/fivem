---
ns: CFX
apiset: client
game: gta5
---

## SET_TIMECYCLE_KEYFRAME_VAR

```c
BOOL SET_TIMECYCLE_KEYFRAME_VAR(char* cycleName, int region, int sample, char* varName, float value);
```

Sets one value of a loaded timecycle cycle. The game stores these as 16-bit floats, so the stored value is rounded.

## Parameters

* **cycleName**: The name of the cycle, e.g. a weather type name such as `EXTRASUNNY`.
* **region**: 0 for the global region, 1 for the urban region.
* **sample**: The time sample index, see [GET_TIMECYCLE_TIME_SAMPLE_COUNT](#_0x9A5F7EBA) and [GET_TIMECYCLE_TIME_SAMPLE_HOUR](#_0x046E467D).
* **varName**: The name of the timecycle variable, e.g. `sky_zenith_col_r`.
* **value**: The new value.

## Return value

Returns true if the cycle, region, sample and variable were valid.

## Examples

```lua
-- tint the noon sky zenith red in both regions
for region = 0, 1 do
  SetTimecycleKeyframeVar('EXTRASUNNY', region, 5, 'sky_zenith_col_r', 0.8)
end
```
