---
ns: CFX
apiset: client
game: gta5
---

## SET_WEATHER_TYPE_PARTICLES

```c
BOOL SET_WEATHER_TYPE_PARTICLES(char* weatherName, char* field, char* settingName);
```

Sets the particle setting a loaded weather type uses for drops, mist or ground splashes, like `DropSettingName`, `MistSettingName` and `GroundSettingName` in `weather.xml`.

Settings are the `WeatherGpuFx` entries in `weather.xml`, e.g. `RAINSTORM_DROP` or `BLIZZARD_DROP`. How much falls depends on the entry's `driveType`: rain entries follow `Rain` (mist only above 0.5), snow entries follow `Snow`, or `SnowMist` when used as the ground setting, and underwater entries always run at full strength. While a weather type with any of the three set is in use, regional effects such as fireflies are off.

## Parameters

* **weatherName**: The name of the weather type, e.g. `EXTRASUNNY`.
* **field**: `Drop`, `Mist` or `Ground`.
* **settingName**: The name of the particle setting, or an empty string for none.

## Return value

Returns true if the weather type, field and particle setting were valid.

## Examples

```lua
-- rain under a sunny sky
SetWeatherTypeParticles('EXTRASUNNY', 'Drop', 'RAINSTORM_DROP')
SetWeatherTypeParticles('EXTRASUNNY', 'Mist', 'RAINSTORM_MIST')
SetWeatherTypeParticles('EXTRASUNNY', 'Ground', 'RAINSTORM_GROUND')
SetWeatherTypeFloat('EXTRASUNNY', 'Rain', 1.0)
```
