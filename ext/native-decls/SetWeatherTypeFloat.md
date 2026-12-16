---
ns: CFX
apiset: client
game: gta5
---

## SET_WEATHER_TYPE_FLOAT

```c
BOOL SET_WEATHER_TYPE_FLOAT(char* weatherName, char* field, float value);
```

Sets a value of a loaded weather type. `Cloud` is only used to pick radio weather reports; for the clouds in the sky, see [SET_WEATHER_TYPE_CLOUD_SETTINGS](#_0x7662331B).

## Parameters

* **weatherName**: The name of the weather type, e.g. `EXTRASUNNY`.
* **field**: The name of the value. These match the float values of an `Item` in `weather.xml`, e.g. `Rain` or `OceanWaveAmplitude`.
* **value**: The new value.

## Return value

Returns true if the weather type and field were valid.

## Examples

```lua
-- a dry THUNDER
SetWeatherTypeFloat('THUNDER', 'Rain', 0.0)
SetWeatherTypeFloat('THUNDER', 'Fog', 0.0)
```
