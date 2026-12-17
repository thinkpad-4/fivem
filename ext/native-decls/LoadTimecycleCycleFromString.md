---
ns: CFX
apiset: client
game: gta5
---

## LOAD_TIMECYCLE_CYCLE_FROM_STRING

```c
BOOL LOAD_TIMECYCLE_CYCLE_FROM_STRING(char* cycleName, char* xml);
```

Loads timecycle cycle data from a string into the loaded cycle named `cycleName`, like [LOAD_TIMECYCLE_CYCLE](#_0xEDF2B005) does from a file.

## Parameters

* **cycleName**: The name of the cycle to load into, e.g. a weather type name such as `EXTRASUNNY`.
* **xml**: The cycle data, in the `timecycle_keyframe_data` format used by the `w_*.xml` weather files.

## Return value

Returns true if the data was read; nothing is changed otherwise.

## Examples

```lua
local xml = LoadResourceFile(GetCurrentResourceName(), 'cycles/purple_dusk.xml')

if LoadTimecycleCycleFromString('NEUTRAL', xml) then
  SetWeatherTypeNowPersist('NEUTRAL')
end
```
