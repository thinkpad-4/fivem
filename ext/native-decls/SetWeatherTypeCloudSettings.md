---
ns: CFX
apiset: client
game: gta5
---

## SET_WEATHER_TYPE_CLOUD_SETTINGS

```c
BOOL SET_WEATHER_TYPE_CLOUD_SETTINGS(char* weatherName, char* cloudSettingsName);
```

Sets the cloud settings (`CloudSettingsName` in `weather.xml`) of a loaded weather type. Cloud colours and density follow on the next frame, the cloud hat only changes at the next cloud transition, e.g. when the weather is set.

Unknown names aren't rejected: they give no cloud hat and default cloud colours and density.

While [SET_CLOUD_SETTINGS_OVERRIDE](#_0x02DEAAC8F8EA7FE7) is active, it is used instead; during a timed or network weather transition, cloud colours and density still blend toward the weather types' own settings.

## Parameters

* **weatherName**: The name of the weather type, e.g. `EXTRASUNNY`.
* **cloudSettingsName**: The name of the cloud settings, e.g. `NOclouds`, `LIGHTclouds`, `STORMclouds`.

## Return value

Returns true if the weather type was valid.

## Examples

```lua
SetWeatherTypeCloudSettings('EXTRASUNNY', 'NOclouds')
```
