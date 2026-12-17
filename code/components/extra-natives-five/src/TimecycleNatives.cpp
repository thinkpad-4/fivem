#include <StdInc.h>
#include <ScriptEngine.h>
#include <Timecycle.h>

#if GTA_FIVE
#include <ResourceManager.h>
#include <VFSManager.h>

#include <tinyxml2.h>

#include <charconv>

struct CycleFileValue
{
	int region;
	int sample;
	int varIndex;
	float value;
};

static rage::tcCycle* GetCycleArgument(fx::ScriptContext& context, const char* nativeName)
{
	auto cycleName = context.CheckArgument<const char*>(0);
	auto cycle = TheTimecycleManager->GetCycle(HashString(cycleName));

	if (!cycle)
	{
		trace("unknown timecycle cycle %s passed to %s\n", cycleName, nativeName);
	}

	return cycle;
}

static int GetKeyframeVarIndex(int region, int sample, const char* varName, const char* nativeName)
{
	if (region < 0 || region >= TimecycleManager::GetCycleRegionCount())
	{
		trace("invalid region %d passed to %s\n", region, nativeName);
		return -1;
	}

	if (sample < 0 || sample >= TimecycleManager::GetTimeSampleCount())
	{
		trace("invalid time sample %d passed to %s\n", sample, nativeName);
		return -1;
	}

	if (const auto varInfo = TimecycleManager::GetConfigVarInfo(varName))
	{
		return varInfo->m_index;
	}

	trace("unknown timecycle var %s passed to %s\n", varName, nativeName);
	return -1;
}

// source is only used in messages: "file <path>" or "passed to <native>"
static bool ParseCycle(const char* data, size_t size, const std::string& source, std::vector<CycleFileValue>& values)
{
	tinyxml2::XMLDocument document;

	if (document.Parse(data, size) != tinyxml2::XML_SUCCESS)
	{
		trace("failed to parse timecycle cycle %s: %s\n", source.c_str(), document.ErrorName());
		return false;
	}

	auto root = document.RootElement();
	auto cycleElement = root ? root->FirstChildElement("cycle") : nullptr;

	if (!cycleElement)
	{
		trace("no cycle element in timecycle cycle %s\n", source.c_str());
		return false;
	}

	static std::unordered_map<std::string, int> varIndices = []()
	{
		std::unordered_map<std::string, int> indices;

		if (const auto varInfos = TimecycleManager::GetConfigVarInfos())
		{
			for (int i = 0; i < TimecycleManager::GetConfigVarInfoCount(); i++)
			{
				if (const auto name = TimecycleManager::GetVarInfoName(varInfos[i]))
				{
					indices[name] = varInfos[i].m_index;
				}
			}
		}

		return indices;
	}();

	// regions in file order like the game's cycle loader, as many as the regions attribute says but never past the cycle
	int regionCount = cycleElement->IntAttribute("regions", TimecycleManager::GetCycleRegionCount());
	regionCount = std::clamp(regionCount, 0, TimecycleManager::GetCycleRegionCount());

	values.reserve(size_t(regionCount) * varIndices.size() * TimecycleManager::GetTimeSampleCount());

	int region = 0;
	auto regionElement = cycleElement->FirstChildElement("region");

	while (regionElement && region < regionCount)
	{
		std::unordered_set<int> varsRead;

		for (auto varElement = regionElement->FirstChildElement(); varElement; varElement = varElement->NextSiblingElement())
		{
			auto it = varIndices.find(varElement->Name());

			// a var listed twice keeps its first row, like the game's cycle loader
			if (it == varIndices.end() || !varsRead.insert(it->second).second || !varElement->GetText())
			{
				continue;
			}

			const char* text = varElement->GetText();

			for (int sample = 0; sample < TimecycleManager::GetTimeSampleCount(); sample++)
			{
				text += strspn(text, " ,\t");

				if (!*text)
				{
					break;
				}

				const char* tokenEnd = text + strcspn(text, " ,\t");

				// same value as atof, which also takes a leading '+'
				float value = 0.0f;
				std::from_chars(text + (*text == '+'), tokenEnd, value);

				values.push_back({ region, sample, it->second, value });
				text = tokenEnd;
			}
		}

		regionElement = regionElement->NextSiblingElement("region");
		region++;
	}

	if (region == 0)
	{
		trace("no region elements in timecycle cycle %s\n", source.c_str());
		return false;
	}

	return true;
}

static bool ReadCycleFile(const char* resourceName, const char* fileName, std::vector<CycleFileValue>& values)
{
	fwRefContainer<fx::Resource> resource = fx::ResourceManager::GetCurrent()->GetResource(resourceName);

	if (!resource.GetRef())
	{
		trace("unknown resource %s passed to LOAD_TIMECYCLE_CYCLE\n", resourceName);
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
		trace("unable to find timecycle cycle file at %s\n", filePath.c_str());
		return false;
	}

	auto data = stream->ReadToEnd();

	return ParseCycle(reinterpret_cast<const char*>(data.data()), data.size(), "file " + filePath, values);
}

// like the game's cycle loader, everything the file doesn't set gets the var's default
static void LoadCycle(rage::tcCycle& cycle, const std::vector<CycleFileValue>& values)
{
	const auto varInfos = TimecycleManager::GetConfigVarInfos();

	for (int region = 0; region < TimecycleManager::GetCycleRegionCount(); region++)
	{
		for (int sample = 0; sample < TimecycleManager::GetTimeSampleCount(); sample++)
		{
			for (int i = 0; i < TimecycleManager::GetConfigVarInfoCount(); i++)
			{
				TheTimecycleManager->SetCycleVar(cycle, region, sample, varInfos[i].m_index, varInfos[i].m_value);
			}
		}
	}

	for (const auto& entry : values)
	{
		TheTimecycleManager->SetCycleVar(cycle, entry.region, entry.sample, entry.varIndex, entry.value);
	}
}
#endif

static InitFunction initFunction([]()
{
	fx::ScriptEngine::RegisterNativeHandler("ACTIVATE_TIMECYCLE_EDITOR", [=](fx::ScriptContext& context)
	{
		TheTimecycleManager->SetActivateEditor(true);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_MODIFIER_STRENGTH", [=](fx::ScriptContext& context)
	{
		float result = 0.0f;

		if (const auto scriptData = TimecycleManager::GetScriptData())
		{
			result = scriptData->m_primaryModifierStrength;
		}

		context.SetResult<float>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_MODIFIER_NAME_BY_INDEX", [=](fx::ScriptContext& context)
	{
		const char* result = "";

		auto index = context.GetArgument<int>(0);

		if (const auto tc = TheTimecycleManager->GetTimecycleByIndex(index))
		{
			result = TheTimecycleManager->GetTimecycleName(*tc).c_str();
		}

		context.SetResult<const char*>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_MODIFIER_INDEX_BY_NAME", [=](fx::ScriptContext& context)
	{
		int result = -1;

		auto name = context.CheckArgument<const char*>(0);

		if (const auto tc = TheTimecycleManager->GetTimecycle(HashString(name)))
		{
			result = TheTimecycleManager->GetTimecycleIndex(*tc);
		}

		context.SetResult<int>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_MODIFIER_COUNT", [=](fx::ScriptContext& context)
	{
		int result = 0;

		if (const auto tcManager = TimecycleManager::GetGameManager())
		{
			result = tcManager->m_modifiers.GetCount();
		}

		context.SetResult<int>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_VAR_COUNT", [=](fx::ScriptContext& context)
	{
		context.SetResult<int>(TimecycleManager::GetConfigVarInfoCount());
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_VAR_NAME_BY_INDEX", [=](fx::ScriptContext& context)
	{
		const char* result = "";

		auto index = context.GetArgument<int>(0);
		
		if (const auto varInfo = TimecycleManager::GetConfigVarInfo(index))
		{
			result = TimecycleManager::GetVarInfoName(*varInfo);
		}

		context.SetResult<const char*>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_VAR_DEFAULT_VALUE_BY_INDEX", [=](fx::ScriptContext& context)
	{
		float result = 0.0f;

		auto index = context.GetArgument<int>(0);

		if (const auto varInfo = TimecycleManager::GetConfigVarInfo(index))
		{
			result = varInfo->m_value;
		}

		context.SetResult<float>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_MODIFIER_VAR_COUNT", [=](fx::ScriptContext& context)
	{
		int result = 0;

		auto tcName = context.CheckArgument<const char*>(0);

		if (const auto tc = TheTimecycleManager->GetTimecycle(tcName))
		{
			result = tc->m_modData.GetCount();
		}

		context.SetResult<int>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_MODIFIER_VAR_NAME_BY_INDEX", [=](fx::ScriptContext& context)
	{
		const char* result = "";

		auto tcName = context.CheckArgument<const char*>(0);
		auto varIndex = context.GetArgument<int>(1);

		if (const auto tc = TheTimecycleManager->GetTimecycle(tcName))
		{
			if (const auto modData = TheTimecycleManager->GetTimecycleModDataByIndex(*tc, varIndex))
			{
				if (const auto varInfo = TimecycleManager::GetConfigVarInfo(modData->m_index))
				{
					result = TimecycleManager::GetVarInfoName(*varInfo);
				}
			}
		}

		context.SetResult<const char*>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_MODIFIER_VAR", [=](fx::ScriptContext& context)
	{
		bool result = false;

		auto tcName = context.CheckArgument<const char*>(0);
		auto varName = context.GetArgument<const char*>(1);

		if (const auto tc = TheTimecycleManager->GetTimecycle(tcName))
		{
			if (const auto modData = TheTimecycleManager->GetTimecycleModData(*tc, varName))
			{
				*context.GetArgument<float*>(2) = modData->m_value1;
				*context.GetArgument<float*>(3) = modData->m_value2;
				result = true;
			}
		}

		context.SetResult<bool>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("SET_TIMECYCLE_MODIFIER_VAR", [=](fx::ScriptContext& context)
	{
		auto tcName = context.CheckArgument<const char*>(0);
		auto varName = context.CheckArgument<const char*>(1);
		auto value1 = context.GetArgument<float>(2);
		auto value2 = context.GetArgument<float>(3);

		if (const auto tc = TheTimecycleManager->GetTimecycle(tcName))
		{
			if (!TheTimecycleManager->DoesTimecycleHasModData(*tc, varName))
			{
				TheTimecycleManager->AddTimecycleModData(*tc, varName);
			}

			TheTimecycleManager->SetTimecycleModData(*tc, std::string(varName), value1, value2);
		}
	});

	fx::ScriptEngine::RegisterNativeHandler("DOES_TIMECYCLE_MODIFIER_HAS_VAR", [=](fx::ScriptContext& context)
	{
		bool result = false;

		auto tcName = context.CheckArgument<const char*>(0);
		auto varName = context.CheckArgument<const char*>(1);

		if (const auto tc = TheTimecycleManager->GetTimecycle(tcName))
		{
			result = TheTimecycleManager->DoesTimecycleHasModData(*tc, varName);
		}

		context.SetResult<bool>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("REMOVE_TIMECYCLE_MODIFIER_VAR", [=](fx::ScriptContext& context)
	{
		auto tcName = context.CheckArgument<const char*>(0);
		auto varName = context.CheckArgument<const char*>(1);

		if (const auto tc = TheTimecycleManager->GetTimecycle(tcName))
		{
			if (TheTimecycleManager->DoesTimecycleHasModData(*tc, varName))
			{
				TheTimecycleManager->RemoveTimecycleModData(*tc, varName);
			}
		}
	});

	fx::ScriptEngine::RegisterNativeHandler("CREATE_TIMECYCLE_MODIFIER", [=](fx::ScriptContext& context)
	{
		int result = -1;

		auto tcName = context.CheckArgument<const char*>(0);
		auto nameLength = strlen(tcName);
		
		if (nameLength >= 2 && nameLength <= 128)
		{
			if (!TimecycleManager::HasTimecycleWithName(tcName))
			{
				if (const auto tc = TheTimecycleManager->CreateTimecycle(tcName))
				{
					result = TheTimecycleManager->GetTimecycleIndex(*tc);
				}
			}
		}

		context.SetResult<int>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("REMOVE_TIMECYCLE_MODIFIER", [=](fx::ScriptContext& context)
	{
		auto tcName = context.CheckArgument<const char*>(0);

		if (const auto tc = TheTimecycleManager->GetTimecycle(tcName))
		{
			TheTimecycleManager->RemoveTimecycle(*tc);
		}
	});

	fx::ScriptEngine::RegisterNativeHandler("CLONE_TIMECYCLE_MODIFIER", [=](fx::ScriptContext& context)
	{
		int result = -1;

		auto origName = context.CheckArgument<const char*>(0);
		auto cloneName = context.CheckArgument<const char*>(1);
		auto nameLength = strlen(cloneName);

		if (nameLength >= 2 && nameLength <= 128)
		{
			if (const auto source = TheTimecycleManager->GetTimecycle(origName))
			{
				if (const auto clone = TheTimecycleManager->CloneTimecycle(*source, cloneName))
				{
					result = TheTimecycleManager->GetTimecycleIndex(*clone);
				}
			}
		}

		context.SetResult<int>(result);
	});

#if GTA_FIVE
	fx::ScriptEngine::RegisterNativeHandler("LOAD_TIMECYCLE_CYCLE", [=](fx::ScriptContext& context)
	{
		bool result = false;

		if (const auto cycle = GetCycleArgument(context, "LOAD_TIMECYCLE_CYCLE"))
		{
			std::vector<CycleFileValue> values;

			// nothing is written unless the whole file was read
			if (ReadCycleFile(context.CheckArgument<const char*>(1), context.CheckArgument<const char*>(2), values))
			{
				LoadCycle(*cycle, values);
				result = true;
			}
		}

		context.SetResult<bool>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("LOAD_TIMECYCLE_CYCLE_FROM_STRING", [=](fx::ScriptContext& context)
	{
		bool result = false;

		if (const auto cycle = GetCycleArgument(context, "LOAD_TIMECYCLE_CYCLE_FROM_STRING"))
		{
			std::string_view xml = context.CheckArgument<const char*>(1);
			std::vector<CycleFileValue> values;

			if (ParseCycle(xml.data(), xml.size(), "passed to LOAD_TIMECYCLE_CYCLE_FROM_STRING", values))
			{
				LoadCycle(*cycle, values);
				result = true;
			}
		}

		context.SetResult<bool>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("SET_TIMECYCLE_KEYFRAME_VAR", [=](fx::ScriptContext& context)
	{
		bool result = false;

		auto region = context.GetArgument<int>(1);
		auto sample = context.GetArgument<int>(2);

		if (const auto cycle = GetCycleArgument(context, "SET_TIMECYCLE_KEYFRAME_VAR"))
		{
			auto varIndex = GetKeyframeVarIndex(region, sample, context.CheckArgument<const char*>(3), "SET_TIMECYCLE_KEYFRAME_VAR");

			if (varIndex >= 0)
			{
				result = TheTimecycleManager->SetCycleVar(*cycle, region, sample, varIndex, context.GetArgument<float>(4));
			}
		}

		context.SetResult<bool>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_KEYFRAME_VAR", [=](fx::ScriptContext& context)
	{
		float result = 0.0f;

		auto region = context.GetArgument<int>(1);
		auto sample = context.GetArgument<int>(2);

		if (const auto cycle = GetCycleArgument(context, "GET_TIMECYCLE_KEYFRAME_VAR"))
		{
			auto varIndex = GetKeyframeVarIndex(region, sample, context.CheckArgument<const char*>(3), "GET_TIMECYCLE_KEYFRAME_VAR");

			if (varIndex >= 0)
			{
				TheTimecycleManager->GetCycleVar(*cycle, region, sample, varIndex, &result);
			}
		}

		context.SetResult<float>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("RESET_TIMECYCLE_CYCLE", [=](fx::ScriptContext& context)
	{
		bool result = false;

		if (const auto cycle = GetCycleArgument(context, "RESET_TIMECYCLE_CYCLE"))
		{
			TheTimecycleManager->ResetCycle(*cycle);
			result = true;
		}

		context.SetResult<bool>(result);
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_TIME_SAMPLE_COUNT", [=](fx::ScriptContext& context)
	{
		context.SetResult<int>(TimecycleManager::GetTimeSampleCount());
	});

	fx::ScriptEngine::RegisterNativeHandler("GET_TIMECYCLE_TIME_SAMPLE_HOUR", [=](fx::ScriptContext& context)
	{
		context.SetResult<float>(TimecycleManager::GetTimeSampleHour(context.GetArgument<int>(0)));
	});
#endif
});
