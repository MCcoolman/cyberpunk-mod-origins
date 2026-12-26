#pragma once

#include <RED4ext/RED4ext.hpp>
#include <RedLib.hpp>

#include <RED4ext/TweakDB.hpp>

namespace ModOrigins::Api
{
enum class ModOriginStatus
{
    Unknown = 0,
    Vanilla = 1,
    Certain = 2,
    Probable = 3,
};

/// Script visible result, see Scripts/ModOrigins.reds
struct ModOriginInfo
{
    ModOriginStatus status{ModOriginStatus::Unknown};
    Red::CString modName;
    uint32_t nexusId{0};
    Red::DynArray<Red::CString> changedBy;
    Red::CString copiedBy;
    uint32_t copiedById{0};
};

struct Facade : Red::IScriptable
{
    static bool IsReady();
    static ModOriginInfo Find(Red::TweakDBID id);
    static bool WriteReport();
    static Red::CString Version();

    RTTI_IMPL_TYPEINFO(Facade);
};
}

RTTI_DEFINE_ENUM(ModOrigins::Api::ModOriginStatus, "ModOriginStatus");

RTTI_DEFINE_CLASS(ModOrigins::Api::ModOriginInfo, "ModOriginInfo", {
    RTTI_PROPERTY(status);
    RTTI_PROPERTY(modName);
    RTTI_PROPERTY(nexusId);
    RTTI_PROPERTY(changedBy);
    RTTI_PROPERTY(copiedBy);
    RTTI_PROPERTY(copiedById);
});

RTTI_DEFINE_CLASS(ModOrigins::Api::Facade, "ModOrigins", {
    RTTI_ABSTRACT();
    RTTI_METHOD(IsReady);
    RTTI_METHOD(Find);
    RTTI_METHOD(WriteReport);
    RTTI_METHOD(Version);
});
