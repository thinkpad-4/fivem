---
ns: CFX
apiset: client
game: gta5
---

## LOAD_WEATHER_TYPE

```c
BOOL LOAD_WEATHER_TYPE(char* weatherName, char* resourceName, char* fileName);
```

Loads a weather type from a file containing an `Item` in the `weather.xml` format into the loaded weather type named `weatherName`. Values missing from the item become 0, false or none, as when the game loads `weather.xml`. `Name` and `TimeCycleFilename` are ignored.

Define the file in the resource's fxmanifest, under the file(s) section.

## Parameters

* **weatherName**: The name of the weather type to load into, e.g. `EXTRASUNNY`.
* **resourceName**: The name of the resource containing the file.
* **fileName**: The path of the file inside the resource.

## Return value

Returns true if the file was found and read; nothing is changed otherwise.

## Examples

```lua
-- fields the item leaves out become 0, false or none
-- weather/storm.xml:
-- <Item>
--   <Cloud value="1.0" />
--   <Rain value="1.0" />
--   <Lightning value="true" />
--   <DropSettingName>THUNDER_DROP</DropSettingName>
--   <CloudSettingsName>STORMclouds</CloudSettingsName>
-- </Item>
LoadWeatherType('EXTRASUNNY', GetCurrentResourceName(), 'weather/storm.xml')
```
