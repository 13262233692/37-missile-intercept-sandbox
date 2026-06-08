#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MissileSandboxGameMode.generated.h"

UCLASS()
class MISSILEINTERCEPTSANDBOX_API AMissileSandboxGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AMissileSandboxGameMode();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MissileSandbox")
    TSubclassOf<class APawn> DefaultMissileClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MissileSandbox|Launch")
    FVector3d LaunchPositionECI = FVector3d(6378137.0, 0.0, 0.0);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MissileSandbox|Launch")
    FVector3d LaunchVelocityECI = FVector3d(500.0, 6000.0, 3000.0);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MissileSandbox|Launch")
    double InitialMass = 30000.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MissileSandbox|Launch")
    double ThrustForce = 500000.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MissileSandbox|Launch")
    double BurnDuration = 250.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "MissileSandbox|Launch")
    double SpecificImpulse = 300.0;

    UFUNCTION(BlueprintCallable, Category = "MissileSandbox")
    void LaunchDefaultMissile();

protected:
    virtual void BeginPlay() override;
};
