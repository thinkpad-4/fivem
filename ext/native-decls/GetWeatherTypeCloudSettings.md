---
ns: CFX
apiset: client
game: gta5
---

## GET_WEATHER_TYPE_CLOUD_SETTINGS

```c
Hash GET_WEATHER_TYPE_CLOUD_SETTINGS(char* weatherName);
```

Gets the cloud settings of a loaded weather type.

## Parameters

* **weatherName**: The name of the weather type, e.g. `EXTRASUNNY`.

## Return value

The hash of the cloud settings name, or 0 if the weather type is invalid.

## Examples

```lua
if GetWeatherTypeCloudSettings('EXTRASUNNY') == GetHashKey('LIGHTclouds') then
  print('vanilla clouds')
end
```
