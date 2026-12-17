---
ns: CFX
apiset: client
game: gta5
---

## SET_WEATHER_TYPE_BOOL

```c
BOOL SET_WEATHER_TYPE_BOOL(char* weatherName, char* field, BOOL value);
```

Sets a flag of a loaded weather type.

`Lightning` bolts and cloud bursts need a cloud hat; without one, lightning only shows as flashes. `Sandstorm` shows nothing on its own: it raises plane and helicopter wind and turbulence once the weather type's wind is strong enough.

## Parameters

* **weatherName**: The name of the weather type, e.g. `EXTRASUNNY`.
* **field**: The name of the flag. These match the bool values of an `Item` in `weather.xml`: `Lightning` and `Sandstorm`.
* **value**: The new value.

## Return value

Returns true if the weather type and field were valid.

## Examples

```lua
SetWeatherTypeBool('OVERCAST', 'Lightning', true)
```
