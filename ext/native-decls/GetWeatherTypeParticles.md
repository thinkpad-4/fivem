---
ns: CFX
apiset: client
game: gta5
---

## GET_WEATHER_TYPE_PARTICLES

```c
Hash GET_WEATHER_TYPE_PARTICLES(char* weatherName, char* field);
```

Gets the particle setting of a loaded weather type, as defined in `weather.xml` or set by [SET_WEATHER_TYPE_PARTICLES](#_0x995D0F9E).

## Parameters

* **weatherName**: The name of the weather type, e.g. `EXTRASUNNY`.
* **field**: `Drop`, `Mist` or `Ground`.

## Return value

The hash of the particle setting's name, or 0 if it has none or the weather type or field is invalid.

## Examples

```lua
if GetWeatherTypeParticles('SNOW', 'Drop') == GetHashKey('VFX_SNOW_HEAVY_DROP') then
  print('heavy snow')
end
```
