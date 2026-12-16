---
ns: CFX
apiset: client
game: gta5
---

## GET_TIMECYCLE_KEYFRAME_VAR

```c
float GET_TIMECYCLE_KEYFRAME_VAR(char* cycleName, int region, int sample, char* varName);
```

Gets one value of a loaded timecycle cycle, as currently stored.

## Parameters

* **cycleName**: The name of the cycle, e.g. a weather type name such as `EXTRASUNNY`.
* **region**: 0 for the global region, 1 for the urban region.
* **sample**: The time sample index.
* **varName**: The name of the timecycle variable, e.g. `sky_zenith_col_r`.

## Return value

The stored value, or 0.0 if the cycle, region, sample or variable is invalid.

## Examples

```lua
for sample = 0, GetTimecycleTimeSampleCount() - 1 do
  print(GetTimecycleTimeSampleHour(sample), GetTimecycleKeyframeVar('EXTRASUNNY', 0, sample, 'sky_zenith_col_r'))
end
```
