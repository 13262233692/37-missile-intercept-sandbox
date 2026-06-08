#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "MissileSandboxHUD.generated.h"

UCLASS()
class MISSILEINTERCEPTSANDBOX_API AMissileSandboxHUD : public AHUD
{
    GENERATED_BODY()

public:
    AMissileSandboxHUD();

    virtual void DrawHUD() override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Display")
    bool bShowTelemetry = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Display")
    bool bShowAtmosphere = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Display")
    bool bShowForces = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Display")
    bool bShowOrbital = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Display")
    bool bShowGuidance = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Style")
    FLinearColor TextColor = FLinearColor(0.0f, 1.0f, 0.0f, 1.0f);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HUD|Style")
    float FontScale = 1.0f;

protected:
    virtual void BeginPlay() override;

private:
    void DrawTelemetryPanel();
    void DrawAtmospherePanel();
    void DrawForcesPanel();
    void DrawOrbitalPanel();
    void DrawGuidancePanel();
    void DrawEngagementStatus();

    float PanelMarginX = 20.0f;
    float PanelMarginY = 20.0f;
    float LineHeight = 18.0f;
    float PanelWidth = 350.0f;
    float PanelPadding = 10.0f;

    UPROPERTY()
    class AMissilePawn* TrackedMissile;

    UPROPERTY()
    class AKKVInterceptorPawn* TrackedKKV;
};
