---
ns: CFX
apiset: client
game: gta5
---

## GET_TIMECYCLE_TIME_SAMPLE_HOUR

```c
float GET_TIMECYCLE_TIME_SAMPLE_HOUR(int sample);
```

Returns the hour a timecycle time sample applies at.

## Parameters

* **sample**: The time sample index.

## Return value

The hour of the time sample, or -1.0 if the index is invalid.

## Examples

```lua
for sample = 0, GetTimecycleTimeSampleCount() - 1 do
  print(sample, GetTimecycleTimeSampleHour(sample))
end
```
