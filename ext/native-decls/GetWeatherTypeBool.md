---
ns: CFX
apiset: client
game: gta5
---

## GET_WEATHER_TYPE_BOOL

```c
BOOL GET_WEATHER_TYPE_BOOL(char* weatherName, char* field);
```

Gets a flag of a loaded weather type, as defined in `weather.xml` or set by [SET_WEATHER_TYPE_BOOL](#_0x8717A484).

## Parameters

* **weatherName**: The name of the weather type, e.g. `EXTRASUNNY`.
* **field**: The name of the flag. These match the bool values of an `Item` in `weather.xml`: `Lightning` and `Sandstorm`.

## Return value

The flag, or false if the weather type or field is invalid.

## Examples

```lua
if GetWeatherTypeBool('THUNDER', 'Lightning') then
  print('THUNDER has lightning')
end
```
