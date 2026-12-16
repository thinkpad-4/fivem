---
ns: CFX
apiset: client
game: gta5
---

## LOAD_TIMECYCLE_CYCLE

```c
BOOL LOAD_TIMECYCLE_CYCLE(char* cycleName, char* resourceName, char* fileName);
```

Loads a timecycle cycle file (the `w_*.xml` weather file format) into the loaded cycle named `cycleName`; a weather type's cycle has the weather type's name. Variables missing from the file are set to their defaults, as when the game loads the map. The `<cycle name>` in the file is ignored.

Define the file in the resource's fxmanifest, under the file(s) section.

## Parameters

* **cycleName**: The name of the cycle to load into, e.g. a weather type name such as `EXTRASUNNY`.
* **resourceName**: The name of the resource containing the cycle file.
* **fileName**: The path of the file inside the resource.

## Return value

Returns true if the file was found and read; nothing is changed otherwise.

## Examples

```lua
if LoadTimecycleCycle('NEUTRAL', GetCurrentResourceName(), 'cycles/purple_dusk.xml') then
  SetWeatherTypeNowPersist('NEUTRAL')
end
```
