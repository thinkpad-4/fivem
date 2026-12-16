---
ns: CFX
apiset: client
game: gta5
---

## RESET_TIMECYCLE_CYCLE

```c
BOOL RESET_TIMECYCLE_CYCLE(char* cycleName);
```

Restores a timecycle cycle to the values it was loaded with, undoing [SET_TIMECYCLE_KEYFRAME_VAR](#_0xB650CDF5) and [LOAD_TIMECYCLE_CYCLE](#_0xEDF2B005).

## Parameters

* **cycleName**: The name of the cycle, e.g. a weather type name such as `EXTRASUNNY`.

## Return value

Returns true if a cycle with that name is loaded.

## Examples

```lua
ResetTimecycleCycle('NEUTRAL')
```
