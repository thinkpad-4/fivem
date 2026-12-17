#include <StdInc.h>
#include <Hooking.h>

#include <ScriptEngine.h>

#include <Resource.h>
#include <ResourceManager.h>
#include <VFSManager.h>
#include <fxScripting.h>

#include <tinyxml2.h>

#include "CrossBuildRuntime.h"
#include "GameInit.h"

static int32_t (*g_weatherGetTypeIndex)(void*, const char*);

struct CWeatherType
{
	uint32_t hashName;
	float sun;
	float cloud;
	float windMin;
	float windMax;
	float rain;
	float snow;
	float snowMist;
	float fog;
	bool lightning;
	bool sandstorm;
	int32_t dropSettingIndex;
	int32_t mistSettingIndex;
	int32_t groundSettingIndex;
	float rippleBumpiness;
	float rippleMinBumpiness;
	float rippleMaxBumpiness;
	float rippleBumpinessWindScale;
	float rippleSpeed;
	float rippleDisturb;
	float rippleVelocityTransfer;
	float oceanBumpiness;
	float deepOceanScale;
	float oceanNoiseMinAmplitude;
	float oceanWaveAmplitude;
	float shoreWaveAmplitude;
	float oceanWaveWindScale;
	float shoreWaveWindScale;
	float oceanWaveMinAmplitude;
	float shoreWaveMinAmplitude;
	float oceanWaveMaxAmplitude;
	float shoreWaveMaxAmplitude;
	float oceanFoamIntensity;
	char timeCycleFilename[64];
	uint32_t cloudSettingsName;
};

static_assert(sizeof(CWeatherType) == 0xC4);
static_assert(offsetof(CWeatherType, rippleBumpiness) == 0x34);
static_assert(offsetof(CWeatherType, oceanFoamIntensity) == 0x7C);
static_assert(offsetof(CWeatherType, cloudSettingsName) == 0xC0);

template <int Build>
struct CWeather
{
	uint32_t numTypes;
	CWeatherType types[(Build >= 3258) ? 32 : 16];
	uint32_t numCycleEntries;
	uint8_t cycle[256];
	uint8_t cycleTimeMult[256];
	uint32_t msPerCycle;
	uint32_t currentMsPerCycle;
	uint32_t cycleTimer;
	uint32_t networkInitNetworkTime;
	uint32_t networkInitCycleTime;
	uint32_t lastSysTime;
	uint32_t systemTime;
	float changeCloudOnSameCloudType;
	float changeCloundOnSameWeatherType;
	uint32_t prevTypeIndex;
	uint32_t nextTypeIndex;
	// and a bunch of other fields...

	int32_t GetTypeIndex(const char* name)
	{
		return g_weatherGetTypeIndex(this, name);
	}
};

template <int Build>
static CWeather<Build>* g_weather;

static bool g_forceSnowPass;
static bool* g_weatherNetFlag;

static uint8_t g_customWeatherCycles[256];
static uint8_t g_customWeatherCycleTimeMults[256];

static std::map<uint32_t, CWeatherType> g_weatherTypeBackups;

// names as used in weather.xml
static const std::map<std::string, float CWeatherType::*, std::less<>> g_weatherTypeFloats = {
	{ "Sun", &CWeatherType::sun },
	{ "Cloud", &CWeatherType::cloud },
	{ "WindMin", &CWeatherType::windMin },
	{ "WindMax", &CWeatherType::windMax },
	{ "Rain", &CWeatherType::rain },
	{ "Snow", &CWeatherType::snow },
	{ "SnowMist", &CWeatherType::snowMist },
	{ "Fog", &CWeatherType::fog },
	{ "RippleBumpiness", &CWeatherType::rippleBumpiness },
	{ "RippleMinBumpiness", &CWeatherType::rippleMinBumpiness },
	{ "RippleMaxBumpiness", &CWeatherType::rippleMaxBumpiness },
	{ "RippleBumpinessWindScale", &CWeatherType::rippleBumpinessWindScale },
	{ "RippleSpeed", &CWeatherType::rippleSpeed },
	{ "RippleDisturb", &CWeatherType::rippleDisturb },
	{ "RippleVelocityTransfer", &CWeatherType::rippleVelocityTransfer },
	{ "OceanBumpiness", &CWeatherType::oceanBumpiness },
	{ "DeepOceanScale", &CWeatherType::deepOceanScale },
	{ "OceanNoiseMinAmplitude", &CWeatherType::oceanNoiseMinAmplitude },
	{ "OceanWaveAmplitude", &CWeatherType::oceanWaveAmplitude },
	{ "ShoreWaveAmplitude", &CWeatherType::shoreWaveAmplitude },
	{ "OceanWaveWindScale", &CWeatherType::oceanWaveWindScale },
	{ "ShoreWaveWindScale", &CWeatherType::shoreWaveWindScale },
	{ "OceanWaveMinAmplitude", &CWeatherType::oceanWaveMinAmplitude },
	{ "ShoreWaveMinAmplitude", &CWeatherType::shoreWaveMinAmplitude },
	{ "OceanWaveMaxAmplitude", &CWeatherType::oceanWaveMaxAmplitude },
	{ "ShoreWaveMaxAmplitude", &CWeatherType::shoreWaveMaxAmplitude },
	{ "OceanFoamIntensity", &CWeatherType::oceanFoamIntensity },
};

// names as used in weather.xml
static const std::map<std::string, bool CWeatherType::*, std::less<>> g_weatherTypeBools = {
	{ "Lightning", &CWeatherType::lightning },
	{ "Sandstorm", &CWeatherType::sandstorm },
};

// gpu particle system: setting count at +0, 0x160 byte settings from +0x30 starting with the name hash
static char* g_gpuFxSystems[3];
static int32_t (*g_gpuFxGetSettingIndex)(char* system, const uint32_t* hash);

// index into the matching gpu fx system's settings, -1 is none
static const std::map<std::string, std::pair<int32_t CWeatherType::*, int>, std::less<>> g_weatherTypeParticles = {
	{ "Drop", { &CWeatherType::dropSettingIndex, 0 } },
	{ "Mist", { &CWeatherType::mistSettingIndex, 1 } },
	{ "Ground", { &CWeatherType::groundSettingIndex, 2 } },
};

static uint32_t GetGpuFxSettingHash(int system, int32_t index)
{
	auto settings = g_gpuFxSystems[system];

	if (index < 0 || uint32_t(index) >= *reinterpret_cast<uint32_t*>(settings))
	{
		return 0;
	}

	return *reinterpret_cast<uint32_t*>(settings + 0x30 + index * 0x160);
}

// read like the game reads weather.xml: anything the item doesn't set is 0, false or none
// source is only used in messages: "file <path>" or "passed to <native>"
static bool ParseWeatherTypeItem(const char* data, size_t size, const std::string& source, CWeatherType& item)
{
	tinyxml2::XMLDocument document;

	if (document.Parse(data, size) != tinyxml2::XML_SUCCESS)
	{
		trace("failed to parse weather type %s: %s\n", source.c_str(), document.ErrorName());
		return false;
	}

	auto root = document.RootElement();

	if (!root)
	{
		trace("no item element in weather type %s\n", source.c_str());
		return false;
	}

	for (const auto& [name, field] : g_weatherTypeFloats)
	{
		item.*field = 0.0f;

		if (auto element = root->FirstChildElement(name.c_str()); element && element->QueryFloatAttribute("value", &(item.*field)) != tinyxml2::XML_SUCCESS)
		{
			trace("invalid %s value in weather type %s\n", name.c_str(), source.c_str());
			return false;
		}
	}

	for (const auto& [name, field] : g_weatherTypeBools)
	{
		item.*field = false;

		if (auto element = root->FirstChildElement(name.c_str()); element && element->QueryBoolAttribute("value", &(item.*field)) != tinyxml2::XML_SUCCESS)
		{
			trace("invalid %s value in weather type %s\n", name.c_str(), source.c_str());
			return false;
		}
	}

	for (const auto& [name, particle] : g_weatherTypeParticles)
	{
		const auto& [field, system] = particle;
		auto element = root->FirstChildElement((name + "SettingName").c_str());
		std::string settingName = element && element->GetText() ? element->GetText() : "";

		uint32_t hash = HashString(settingName.c_str());
		item.*field = g_gpuFxGetSettingIndex(g_gpuFxSystems[system], &hash);

		// unknown settings are none like in the game, vanilla files use "-" for none
		if (item.*field < 0 && !settingName.empty() && settingName != "-")
		{
			trace("unknown %s particle setting %s in weather type %s, using none\n", name.c_str(), settingName.c_str(), source.c_str());
		}
	}

	auto cloudElement = root->FirstChildElement("CloudSettingsName");
	item.cloudSettingsName = HashString(cloudElement && cloudElement->GetText() ? cloudElement->GetText() : "");

	return true;
}

static void LoadWeatherTypeItem(CWeatherType& type, const CWeatherType& item)
{
	g_weatherTypeBackups.try_emplace(type.hashName, type);
	type = item;
}

static bool ReadWeatherTypeFile(const char* resourceName, const char* fileName, CWeatherType& item)
{
	fwRefContainer<fx::Resource> resource = fx::ResourceManager::GetCurrent()->GetResource(resourceName);

	if (!resource.GetRef())
	{
		trace("unknown resource %s passed to LOAD_WEATHER_TYPE\n", resourceName);
		return false;
	}

	std::string filePath = resource->GetPath();

	if (char c = filePath[filePath.length() - 1]; c != '/' && c != '\\')
	{
		filePath += '/';
	}

	filePath += fileName;

	fwRefContainer<vfs::Stream> stream = vfs::OpenRead(filePath);

	if (!stream.GetRef())
	{
		trace("unable to find weather type file at %s\n", filePath.c_str());
		return false;
	}

	auto data = stream->ReadToEnd();

	return ParseWeatherTypeItem(reinterpret_cast<const char*>(data.data()), data.size(), "file " + filePath, item);
}

template <int Build>
static CWeatherType* GetWeatherTypeArgument(fx::ScriptContext& context, const char* nativeName)
{
	auto& weather = *g_weather<Build>;
	auto weatherName = context.CheckArgument<const char*>(0);
	int32_t typeIndex = weather.GetTypeIndex(weatherName);

	if (typeIndex < 0 || uint32_t(typeIndex) >= weather.numTypes)
	{
		trace("unknown weather type %s passed to %s\n", weatherName, nativeName);
		return nullptr;
	}

	return &weather.types[typeIndex];
}

static float CWeatherType::* GetWeatherTypeFloatArgument(const char* field, const char* nativeName)
{
	if (const auto it = g_weatherTypeFloats.find(field); it != g_weatherTypeFloats.end())
	{
		return it->second;
	}

	trace("unknown weather type field %s passed to %s\n", field, nativeName);
	return nullptr;
}

static bool CWeatherType::* GetWeatherTypeBoolArgument(const char* field, const char* nativeName)
{
	if (const auto it = g_weatherTypeBools.find(field); it != g_weatherTypeBools.end())
	{
		return it->second;
	}

	trace("unknown weather type field %s passed to %s\n", field, nativeName);
	return nullptr;
}

template <int Build>
static void RevertWeatherTypes()
{
	auto& weather = *g_weather<Build>;

	for (const auto& [hash, backup] : g_weatherTypeBackups)
	{
		for (uint32_t i = 0; i < weather.numTypes; i++)
		{
			if (weather.types[i].hashName == hash)
			{
				weather.types[i] = backup;
			}
		}
	}

	g_weatherTypeBackups.clear();
}

template<typename T>
static void AddStopCallback(T&& stopCb)
{
	fx::OMPtr<IScriptRuntime> runtime;

	if (FX_SUCCEEDED(fx::GetCurrentScriptRuntime(&runtime)))
	{
		fx::Resource* resource = reinterpret_cast<fx::Resource*>(runtime->GetParentObject());

		resource->OnStop.Connect(stopCb);
	}
}

template <int Build>
static void RegisterExtraWeatherNatives()
{
	fx::ScriptEngine::RegisterNativeHandler("SET_WEATHER_CYCLE_ENTRY", [](fx::ScriptContext& context)
	{
		int index = context.GetArgument<int>(0);
		const char* weatherName = context.CheckArgument<const char*>(1);
		int timeMult = context.GetArgument<int>(2);

		auto& weather = *g_weather<Build>;

		int32_t typeIndex = weather.GetTypeIndex(weatherName);

		if (index < 0 || index > 255 || typeIndex < 0 || typeIndex >= weather.numTypes || timeMult < 1 || timeMult > 255)
		{
			return context.SetResult(false);
		}

		g_customWeatherCycles[index] = (uint8_t)typeIndex;
		g_customWeatherCycleTimeMults[index] = (uint8_t)timeMult;

		return context.SetResult(true);
	});

	fx::ScriptEngine::RegisterNativeHandler("APPLY_WEATHER_CYCLES", [](fx::ScriptContext& context)
	{
		int numCycleEntries = context.GetArgument<int>(0);
		int msPerCycle = context.GetArgument<int>(1);

		auto& weather = *g_weather<Build>;

		if (numCycleEntries < 1 || numCycleEntries > 255 || msPerCycle < 1000 || msPerCycle > 86400000)
		{
			return context.SetResult(false);
		}

		int systemTime = 0;

		for (int i = 0; i < numCycleEntries; i++)
		{
			uint8_t cycleType = g_customWeatherCycles[i];
			uint8_t cycleTimeMult = g_customWeatherCycleTimeMults[i];

			if (cycleType >= weather.numTypes || cycleTimeMult < 1)
			{
				return context.SetResult(false);
			}

			systemTime += msPerCycle * cycleTimeMult;
		}

		weather.numCycleEntries = numCycleEntries;
		weather.msPerCycle = msPerCycle;
		weather.systemTime = systemTime;

		for (int i = 0; i < numCycleEntries; i++)
		{
			weather.cycle[i] = g_customWeatherCycles[i];
			weather.cycleTimeMult[i] = g_customWeatherCycleTimeMults[i];
		}

		return context.SetResult(true);
	});

	fx::ScriptEngine::RegisterNativeHandler("SET_WEATHER_TYPE_FLOAT", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "SET_WEATHER_TYPE_FLOAT");
		auto field = GetWeatherTypeFloatArgument(context.CheckArgument<const char*>(1), "SET_WEATHER_TYPE_FLOAT");

		if (!type || !field)
		{
			return context.SetResult(false);
		}

		g_weatherTypeBackups.try_emplace(type->hashName, *type);
		type->*field = context.GetArgument<float>(2);

		return context.SetResult(true);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_WEATHER_TYPE_FLOAT", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "GET_WEATHER_TYPE_FLOAT");
		auto field = GetWeatherTypeFloatArgument(context.CheckArgument<const char*>(1), "GET_WEATHER_TYPE_FLOAT");

		if (!type || !field)
		{
			return context.SetResult(0.0f);
		}

		return context.SetResult(type->*field);
	});

	fx::ScriptEngine::RegisterNativeHandler("SET_WEATHER_TYPE_BOOL", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "SET_WEATHER_TYPE_BOOL");
		auto field = GetWeatherTypeBoolArgument(context.CheckArgument<const char*>(1), "SET_WEATHER_TYPE_BOOL");

		if (!type || !field)
		{
			return context.SetResult(false);
		}

		g_weatherTypeBackups.try_emplace(type->hashName, *type);
		type->*field = context.GetArgument<bool>(2);

		return context.SetResult(true);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_WEATHER_TYPE_BOOL", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "GET_WEATHER_TYPE_BOOL");
		auto field = GetWeatherTypeBoolArgument(context.CheckArgument<const char*>(1), "GET_WEATHER_TYPE_BOOL");

		return context.SetResult(type && field ? type->*field : false);
	});

	fx::ScriptEngine::RegisterNativeHandler("SET_WEATHER_TYPE_PARTICLES", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "SET_WEATHER_TYPE_PARTICLES");
		auto fieldName = context.CheckArgument<const char*>(1);
		auto settingName = context.GetArgument<const char*>(2);
		auto it = g_weatherTypeParticles.find(fieldName);

		if (it == g_weatherTypeParticles.end())
		{
			trace("unknown weather type particle field %s passed to SET_WEATHER_TYPE_PARTICLES\n", fieldName);
			return context.SetResult(false);
		}

		if (!type)
		{
			return context.SetResult(false);
		}

		const auto& [field, system] = it->second;
		int32_t index = -1;

		if (settingName && settingName[0])
		{
			uint32_t hash = HashString(settingName);
			index = g_gpuFxGetSettingIndex(g_gpuFxSystems[system], &hash);

			if (index < 0)
			{
				trace("unknown %s particle setting %s passed to SET_WEATHER_TYPE_PARTICLES\n", fieldName, settingName);
				return context.SetResult(false);
			}
		}

		g_weatherTypeBackups.try_emplace(type->hashName, *type);
		type->*field = index;

		return context.SetResult(true);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_WEATHER_TYPE_PARTICLES", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "GET_WEATHER_TYPE_PARTICLES");
		auto fieldName = context.CheckArgument<const char*>(1);
		auto it = g_weatherTypeParticles.find(fieldName);

		if (it == g_weatherTypeParticles.end())
		{
			trace("unknown weather type particle field %s passed to GET_WEATHER_TYPE_PARTICLES\n", fieldName);
			return context.SetResult<uint32_t>(0);
		}

		if (!type)
		{
			return context.SetResult<uint32_t>(0);
		}

		const auto& [field, system] = it->second;
		return context.SetResult<uint32_t>(GetGpuFxSettingHash(system, type->*field));
	});

	fx::ScriptEngine::RegisterNativeHandler("SET_WEATHER_TYPE_CLOUD_SETTINGS", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "SET_WEATHER_TYPE_CLOUD_SETTINGS");

		if (!type)
		{
			return context.SetResult(false);
		}

		g_weatherTypeBackups.try_emplace(type->hashName, *type);
		type->cloudSettingsName = HashString(context.CheckArgument<const char*>(1));

		return context.SetResult(true);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_WEATHER_TYPE_CLOUD_SETTINGS", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "GET_WEATHER_TYPE_CLOUD_SETTINGS");

		return context.SetResult<uint32_t>(type ? type->cloudSettingsName : 0);
	});

	fx::ScriptEngine::RegisterNativeHandler("LOAD_WEATHER_TYPE", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "LOAD_WEATHER_TYPE");

		if (!type)
		{
			return context.SetResult(false);
		}

		// nothing is written unless the whole file was read
		CWeatherType item = *type;

		if (!ReadWeatherTypeFile(context.CheckArgument<const char*>(1), context.CheckArgument<const char*>(2), item))
		{
			return context.SetResult(false);
		}

		LoadWeatherTypeItem(*type, item);

		return context.SetResult(true);
	});

	fx::ScriptEngine::RegisterNativeHandler("LOAD_WEATHER_TYPE_FROM_STRING", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "LOAD_WEATHER_TYPE_FROM_STRING");

		if (!type)
		{
			return context.SetResult(false);
		}

		std::string_view xml = context.CheckArgument<const char*>(1);
		CWeatherType item = *type;

		if (!ParseWeatherTypeItem(xml.data(), xml.size(), "passed to LOAD_WEATHER_TYPE_FROM_STRING", item))
		{
			return context.SetResult(false);
		}

		LoadWeatherTypeItem(*type, item);

		return context.SetResult(true);
	});

	fx::ScriptEngine::RegisterNativeHandler("RESET_WEATHER_TYPE", [](fx::ScriptContext& context)
	{
		auto type = GetWeatherTypeArgument<Build>(context, "RESET_WEATHER_TYPE");

		if (!type)
		{
			return context.SetResult(false);
		}

		if (const auto it = g_weatherTypeBackups.find(type->hashName); it != g_weatherTypeBackups.end())
		{
			*type = it->second;
			g_weatherTypeBackups.erase(it);
		}

		return context.SetResult(true);
	});

	OnKillNetworkDone.Connect([]()
	{
		RevertWeatherTypes<Build>();
	});
}

static InitFunction initFunction([]()
{
	fx::ScriptEngine::RegisterNativeHandler("FORCE_SNOW_PASS", [](fx::ScriptContext& context)
	{
		bool value = context.GetArgument<bool>(0);
		g_forceSnowPass = value;

		AddStopCallback([]()
		{
			g_forceSnowPass = false;
		});
	});

	fx::ScriptEngine::RegisterNativeHandler("SET_WEATHER_OWNED_BY_NETWORK", [](fx::ScriptContext& context)
	{
		*g_weatherNetFlag = context.GetArgument<bool>(0);

		AddStopCallback([]()
		{
			*g_weatherNetFlag = true;
		});
	});

	if (xbr::IsGameBuildOrGreater<3258>())
	{
		RegisterExtraWeatherNatives<3258>();
	}
	else
	{
		RegisterExtraWeatherNatives<0>();
	}
});

template <int Build>
static uint32_t weatherGetTypeIndexSnowHook(void* a1, const char* a2)
{
	if (g_forceSnowPass)
	{
		return g_weather<Build>->prevTypeIndex;
	}

	return g_weatherGetTypeIndex(a1, a2);
}

static HookFunction hookFunction([]()
{
	{
		auto location1 = hook::get_pattern<char>("48 8D 35 ? ? ? ? 3B C8");
		auto location2 = (xbr::IsGameBuildOrGreater<3095>()) ? hook::get_pattern<char>("44 88 7D 30 E8 ? ? ? ? 48 8D 15") : hook::get_pattern<char>("C6 45 20 00 E8 ? ? ? ? 48 8D 15");

		hook::set_call(&g_weatherGetTypeIndex, location2 + 23);

		if (xbr::IsGameBuildOrGreater<3258>())
		{
			g_weather<3258> = hook::get_address<CWeather<3258>*>(location1 + 3);
			hook::call(location2 + 23, weatherGetTypeIndexSnowHook<3258>);
		}
		else
		{
			g_weather<0> = hook::get_address<CWeather<0>*>(location1 + 3);
			hook::call(location2 + 23, weatherGetTypeIndexSnowHook<0>);
		}
	}

	{
		auto location = hook::get_call(hook::get_pattern<char>("E8 ? ? ? ? 84 C0 75 4F EB 3C"));

		// in 2060+ this is obfuscated a bit
		if (xbr::IsGameBuildOrGreater<2060>())
		{
			g_weatherNetFlag = hook::get_address<bool*>(hook::get_call(location) + 2);
		}
		else
		{
			g_weatherNetFlag = hook::get_address<bool*>(location + 2);
		}
	}

	{
		// setting lookups in the weather.xml type loader, each ends in the store to its CWeatherType field
		auto drop = hook::get_pattern<char>("48 8D 54 24 30 48 8D 0D ? ? ? ? 89 44 24 30 E8 ? ? ? ? 48 63 0F 48 69 C9 C4 00 00 00 89 44 39 2C");
		auto mist = hook::get_pattern<char>("48 8D 54 24 30 48 8D 0D ? ? ? ? 89 44 24 30 E8 ? ? ? ? 48 63 0F 48 69 C9 C4 00 00 00 89 44 39 30");
		auto ground = hook::get_pattern<char>("48 8D 54 24 30 48 8D 0D ? ? ? ? 89 44 24 30 E8 ? ? ? ? 48 63 0F 48 69 C9 C4 00 00 00 89 44 39 34");

		hook::set_call(&g_gpuFxGetSettingIndex, drop + 16);

		g_gpuFxSystems[0] = hook::get_address<char*>(drop + 8);
		g_gpuFxSystems[1] = hook::get_address<char*>(mist + 8);
		g_gpuFxSystems[2] = hook::get_address<char*>(ground + 8);
	}
});
