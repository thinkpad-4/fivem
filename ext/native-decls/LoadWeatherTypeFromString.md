---
ns: CFX
apiset: client
game: gta5
---

## LOAD_WEATHER_TYPE_FROM_STRING

```c
BOOL LOAD_WEATHER_TYPE_FROM_STRING(char* weatherName, char* xml);
```

Loads a weather type item from a string into the loaded weather type named `weatherName`, like [LOAD_WEATHER_TYPE](#_0x19779EA7) does from a file.

## Parameters

* **weatherName**: The name of the weather type to load into, e.g. `EXTRASUNNY`.
* **xml**: The item, in the format of an `Item` in `weather.xml`.

## Return value

Returns true if the item was read; nothing is changed otherwise.

## Examples

```lua
-- fields the item leaves out become 0, false or none
LoadWeatherTypeFromString('EXTRASUNNY', [[
<Item>
  <Rain value="1.0" />
  <DropSettingName>RAINSTORM_DROP</DropSettingName>
</Item>
]])
```
