#include "Api.hpp"
#include "Runtime.hpp"

RED4EXT_C_EXPORT bool RED4EXT_CALL Main(RED4ext::v1::PluginHandle aHandle, RED4ext::v1::EMainReason aReason,
                                        const RED4ext::v1::Sdk* aSdk)
{
    switch (aReason)
    {
    case RED4ext::v1::EMainReason::Load:
    {
        Red::TypeInfoRegistrar::RegisterDiscovered();

        // Loading the scripts from here keeps them away from the game if the plugin itself can't be loaded.
        aSdk->scripts->Add(aHandle, L"Scripts");
        aSdk->logger->Info(aHandle, "Building the index in the background, see report.txt for the result");

        ModOrigins::Runtime::Get().Start();
        break;
    }
    case RED4ext::v1::EMainReason::Unload:
    {
        ModOrigins::Runtime::Get().Stop();
        break;
    }
    }

    return true;
}

RED4EXT_C_EXPORT void RED4EXT_CALL Query(RED4ext::v1::PluginInfo* aInfo)
{
    aInfo->name = L"ModOrigins";
    aInfo->author = L"MCcoolman";
    aInfo->version =
        RED4EXT_V1_SEMVER(MODORIGINS_VERSION_MAJOR, MODORIGINS_VERSION_MINOR, MODORIGINS_VERSION_PATCH);
    aInfo->runtime = RED4EXT_V1_RUNTIME_VERSION_INDEPENDENT;
    aInfo->sdk = RED4EXT_V1_SDK_VERSION_1_0_0_COMPAT_0_5_0;
}

RED4EXT_C_EXPORT uint32_t RED4EXT_CALL Supports()
{
    return RED4EXT_API_VERSION_1_COMPAT_0;
}
