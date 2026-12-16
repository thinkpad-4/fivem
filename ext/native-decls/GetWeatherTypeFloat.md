---
ns: CFX
apiset: client
game: gta5
---

## GET_WEATHER_TYPE_FLOAT

```c
float GET_WEATHER_TYPE_FLOAT(char* weatherName, char* field);
```

Gets a value of a loaded weather type, as defined in `weather.xml` or set by [SET_WEATHER_TYPE_FLOAT](#_0xC86F8652).

## Parameters

* **weatherName**: The name of the weather type, e.g. `EXTRASUNNY`.
* **field**: The name of the value. These match the float values of an `Item` in `weather.xml`, e.g. `Rain`.

## Return value

The value, or 0.0 if the weather type or field is invalid.

## Examples

```lua
print(GetWeatherTypeFloat('RAIN', 'Rain'))
```
