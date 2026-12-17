---
ns: CFX
apiset: client
game: gta5
---

## RESET_WEATHER_TYPE

```c
BOOL RESET_WEATHER_TYPE(char* weatherName);
```

Restores a weather type to the values it was loaded with, undoing all changes made by the weather type setters and loaders.

## Parameters

* **weatherName**: The name of the weather type, e.g. `EXTRASUNNY`.

## Return value

Returns true if the weather type was valid.

## Examples

```lua
ResetWeatherType('THUNDER')
```
