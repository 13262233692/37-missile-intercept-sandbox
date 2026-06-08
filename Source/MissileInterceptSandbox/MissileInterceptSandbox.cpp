#include "MissileInterceptSandbox.h"
#include "Modules/ModuleManager.h"

DEFINE_LOG_CATEGORY(LogMissileSandbox);

class FMissileInterceptSandboxModule : public FDefaultGameModuleImpl
{
public:
    virtual void StartupModule() override
    {
        UE_LOG(LogMissileSandbox, Log, TEXT("MissileInterceptSandbox module started"));
    }

    virtual void ShutdownModule() override
    {
        UE_LOG(LogMissileSandbox, Log, TEXT("MissileInterceptSandbox module shut down"));
    }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FMissileInterceptSandboxModule, MissileInterceptSandbox, "MissileInterceptSandbox");
