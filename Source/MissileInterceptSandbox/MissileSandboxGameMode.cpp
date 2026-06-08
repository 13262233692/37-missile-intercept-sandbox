#include "MissileSandboxGameMode.h"
#include "MissilePawn.h"
#include "MissileInterceptSandbox.h"

AMissileSandboxGameMode::AMissileSandboxGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AMissileSandboxGameMode::BeginPlay()
{
    Super::BeginPlay();

    UE_LOG(LogMissileSandbox, Log, TEXT("MissileSandbox GameMode initialized"));
}

void AMissileSandboxGameMode::LaunchDefaultMissile()
{
    UWorld* World = GetWorld();
    if (!World) return;

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    AMissilePawn* Missile = World->SpawnActor<AMissilePawn>(AMissilePawn::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);

    if (Missile)
    {
        Missile->LaunchMissile(
            LaunchPositionECI,
            LaunchVelocityECI,
            InitialMass,
            ThrustForce,
            BurnDuration,
            SpecificImpulse
        );

        UE_LOG(LogMissileSandbox, Log, TEXT("Default missile spawned and launched from ECI (%.1f, %.1f, %.1f)"),
            LaunchPositionECI.X, LaunchPositionECI.Y, LaunchPositionECI.Z);
    }
}
