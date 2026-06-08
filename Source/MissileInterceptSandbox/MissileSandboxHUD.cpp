#include "MissileSandboxHUD.h"
#include "MissilePawn.h"
#include "KKVInterceptorPawn.h"
#include "ProportionalNavigationComponent.h"
#include "InterceptGameMode.h"
#include "Engine/Canvas.h"
#include "MissileInterceptSandbox.h"

AMissileSandboxHUD::AMissileSandboxHUD()
{
}

void AMissileSandboxHUD::BeginPlay()
{
    Super::BeginPlay();
}

void AMissileSandboxHUD::DrawHUD()
{
    Super::DrawHUD();

    if (!bShowTelemetry) return;

    TrackedMissile = Cast<AMissilePawn>(GetOwningPawn());

    TrackedKKV = nullptr;
    UWorld* World = GetWorld();
    if (World)
    {
        AInterceptGameMode* GM = Cast<AInterceptGameMode>(World->GetAuthGameMode());
        if (GM && GM->KKVInterceptor)
        {
            TrackedKKV = GM->KKVInterceptor;
        }
        else
        {
            TArray<AActor*> KKVs;
            UGameplayStatics::GetAllActorsOfClass(World, AKKVInterceptorPawn::StaticClass(), KKVs);
            if (KKVs.Num() > 0)
            {
                TrackedKKV = Cast<AKKVInterceptorPawn>(KKVs[0]);
            }
        }
    }

    if (bShowOrbital && TrackedMissile) DrawOrbitalPanel();
    if (bShowAtmosphere && TrackedMissile) DrawAtmospherePanel();
    if (bShowForces && TrackedMissile) DrawForcesPanel();
    if (TrackedMissile) DrawTelemetryPanel();
    if (bShowGuidance && TrackedKKV) DrawGuidancePanel();
    DrawEngagementStatus();
}

void AMissileSandboxHUD::DrawTelemetryPanel()
{
    if (!TrackedMissile) return;

    float X = PanelMarginX;
    float Y = PanelMarginY;

    FColor BGColor(0, 0, 0, 180);
    DrawRect(BGColor, X, Y, PanelWidth, LineHeight * 12 + PanelPadding * 2);

    float TextX = X + PanelPadding;
    float TextY = Y + PanelPadding;

    DrawText(TEXT("=== MISSILE TELEMETRY ==="), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight * 1.5f;

    DrawText(FString::Printf(TEXT("Mission Time:  %.2f s"), TrackedMissile->MissionTime), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("Mass:          %.1f kg"), TrackedMissile->CurrentMass), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    FString ThrustStr = TrackedMissile->bIsThrusting
        ? FString::Printf(TEXT("Thrust:        ACTIVE (%.0f N)"), TrackedMissile->ThrustForce)
        : TEXT("Thrust:        COAST");
    DrawText(ThrustStr, TrackedMissile->bIsThrusting ? FColor::Green : FColor::Gray, TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("Altitude:      %.1f m (%.1f km)"), TrackedMissile->Altitude, TrackedMissile->Altitude / 1000.0), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("Speed:         %.1f m/s (%.1f km/s)"), TrackedMissile->Speed, TrackedMissile->Speed / 1000.0), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("Mach:          %.2f"), TrackedMissile->MachNumber), TrackedMissile->MachNumber > 5.0 ? FColor::Red : TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    FString PhaseStr;
    if (TrackedMissile->Altitude < 80000.0)
        PhaseStr = TEXT("Phase:         BOOST / ATMOSPHERIC");
    else if (TrackedMissile->Altitude < 200000.0)
        PhaseStr = TEXT("Phase:         TRANS-ATMOSPHERIC");
    else
        PhaseStr = TEXT("Phase:         MIDCOURSE (EXOATMOSPHERIC)");
    DrawText(PhaseStr, FColor::Cyan, TextX, TextY);
}

void AMissileSandboxHUD::DrawAtmospherePanel()
{
    if (!TrackedMissile || !TrackedMissile->AtmosphereModel) return;

    float X = PanelMarginX;
    float Y = PanelMarginY + LineHeight * 14;

    FISAAtmosphereData Atm = TrackedMissile->CurrentAeroForces.MachNumber > 0
        ? TrackedMissile->AtmosphereModel->GetAtmosphereAtAltitude(TrackedMissile->Altitude)
        : TrackedMissile->AtmosphereModel->GetAtmosphereAtAltitude(0.0);

    FColor BGColor(0, 0, 0, 180);
    DrawRect(BGColor, X, Y, PanelWidth, LineHeight * 7 + PanelPadding * 2);

    float TextX = X + PanelPadding;
    float TextY = Y + PanelPadding;

    DrawText(TEXT("=== ISA ATMOSPHERE ==="), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight * 1.5f;

    DrawText(FString::Printf(TEXT("Temperature:   %.2f K"), Atm.Temperature), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Pressure:      %.2f Pa"), Atm.Pressure), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Density:       %.6e kg/m3"), Atm.Density), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Speed of Sound:%.2f m/s"), Atm.SpeedOfSound), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Viscosity:     %.6e Pa*s"), Atm.DynamicViscosity), TextColor.ToFColor(true), TextX, TextY);
}

void AMissileSandboxHUD::DrawForcesPanel()
{
    if (!TrackedMissile) return;

    float X = PanelMarginX + PanelWidth + 10.0f;
    float Y = PanelMarginY;

    const FAeroForces& Forces = TrackedMissile->CurrentAeroForces;

    FColor BGColor(0, 0, 0, 180);
    DrawRect(BGColor, X, Y, PanelWidth, LineHeight * 10 + PanelPadding * 2);

    float TextX = X + PanelPadding;
    float TextY = Y + PanelPadding;

    DrawText(TEXT("=== AERO FORCES (Body) ==="), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight * 1.5f;

    DrawText(FString::Printf(TEXT("Q (Dyn Press): %.1f Pa"), Forces.DynamicPressure), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Cd Total:      %.4f"), Forces.DragCoefficient), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("CL:            %.4f"), Forces.LiftCoefficient), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("AoA:           %.2f deg"), FMath::RadiansToDegrees(Forces.AngleOfAttack)), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Sideslip:      %.2f deg"), FMath::RadiansToDegrees(Forces.SideslipAngle)), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    double DragMag = Forces.DragForce_Body.Length();
    double LiftMag = Forces.LiftForce_Body.Length();
    DrawText(FString::Printf(TEXT("Drag Force:    %.1f N"), DragMag), FColor::Red, TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Lift Force:    %.1f N"), LiftMag), FColor::Cyan, TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Reynolds:      %.3e"), Forces.ReynoldsNumber), TextColor.ToFColor(true), TextX, TextY);
}

void AMissileSandboxHUD::DrawOrbitalPanel()
{
    if (!TrackedMissile || !TrackedMissile->OrbitalMechanics) return;

    float X = PanelMarginX + PanelWidth + 10.0f;
    float Y = PanelMarginY + LineHeight * 12;

    const FMissileState& State = TrackedMissile->OrbitalMechanics->GetCurrentState();

    FColor BGColor(0, 0, 0, 180);
    DrawRect(BGColor, X, Y, PanelWidth, LineHeight * 8 + PanelPadding * 2);

    float TextX = X + PanelPadding;
    float TextY = Y + PanelPadding;

    DrawText(TEXT("=== ORBITAL MECHANICS (F64) ==="), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight * 1.5f;

    DrawText(FString::Printf(TEXT("Pos ECI X:     %.1f m"), State.Position_ECI.X), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Pos ECI Y:     %.1f m"), State.Position_ECI.Y), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Pos ECI Z:     %.1f m"), State.Position_ECI.Z), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Vel ECI X:     %.1f m/s"), State.Velocity_ECI.X), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Vel ECI Y:     %.1f m/s"), State.Velocity_ECI.Y), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;
    DrawText(FString::Printf(TEXT("Vel ECI Z:     %.1f m/s"), State.Velocity_ECI.Z), TextColor.ToFColor(true), TextX, TextY);
}

void AMissileSandboxHUD::DrawGuidancePanel()
{
    if (!TrackedKKV) return;

    float X = PanelMarginX;
    float Y = PanelMarginY + LineHeight * 22;

    const FGuidanceOutput& G = TrackedKKV->CurrentGuidance;
    const FDivertThrusterState& D = TrackedKKV->DivertState;

    FColor BGColor(0, 0, 0, 180);
    DrawRect(BGColor, X, Y, PanelWidth, LineHeight * 16 + PanelPadding * 2);

    float TextX = X + PanelPadding;
    float TextY = Y + PanelPadding;

    DrawText(TEXT("=== KKV PN GUIDANCE ==="), FColor::Yellow, TextX, TextY);
    TextY += LineHeight * 1.5f;

    FString StatusStr = TrackedKKV->bHasIntercepted ? TEXT("INTERCEPT!") :
                        (G.bHasValidSolution ? TEXT("TRACKING") : TEXT("NO SOLUTION"));
    FColor StatusColor = TrackedKKV->bHasIntercepted ? FColor::Red :
                         (G.bHasValidSolution ? FColor::Green : FColor::Gray);
    DrawText(FString::Printf(TEXT("Status:        %s"), *StatusStr), StatusColor, TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("Range:         %.1f km"), G.RangeToTarget / 1000.0), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("Closing Vel:   %.1f m/s"), G.ClosingVelocity), 
             G.ClosingVelocity > 0.0 ? FColor::Green : FColor::Red, TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("LOS Rate:      %.6f rad/s"), G.LOS_RateMagnitude), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("Time-to-Go:    %.2f s"), G.TimeToGo), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("Cmd Accel:     %.2f m/s2"), G.CommandedAccelMagnitude), 
             G.CommandedAccelMagnitude > 200.0 ? FColor::Red : TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("Nav Constant:  %.1f"), TrackedKKV->Guidance ? TrackedKKV->Guidance->NavigationConstant : 0.0), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    FString DivertStr = FString::Printf(TEXT("Divert: %s%s %s%s"),
        D.bPortFiring ? TEXT("P") : TEXT("-"),
        D.bStarboardFiring ? TEXT("S") : TEXT("-"),
        D.bDorsalFiring ? TEXT("D") : TEXT("-"),
        D.bVentralFiring ? TEXT("V") : TEXT("-"));
    DrawText(FString::Printf(TEXT("Thrusters:     %s (Duty:%.0f%%)"), *DivertStr, D.ThrusterDutyCycle * 100.0), 
             D.ThrusterDutyCycle > 0.0 ? FColor::Yellow : FColor::Gray, TextX, TextY);
    TextY += LineHeight;

    DrawText(FString::Printf(TEXT("KKV Mass:      %.1f kg"), TrackedKKV->CurrentMass), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    FString SustainerStr = TrackedKKV->bIsSustainerBurning ? TEXT("SUSTAINER ON") : TEXT("SUSTAINER OFF");
    DrawText(FString::Printf(TEXT("Sustainer:     %s"), *SustainerStr), 
             TrackedKKV->bIsSustainerBurning ? FColor::Green : FColor::Gray, TextX, TextY);
    TextY += LineHeight;

    if (G.bTerminalDive)
    {
        DrawText(TEXT("*** TERMINAL DIVE ***"), FColor::Red, TextX, TextY);
    }
}

void AMissileSandboxHUD::DrawEngagementStatus()
{
    UWorld* World = GetWorld();
    if (!World) return;

    AInterceptGameMode* GM = Cast<AInterceptGameMode>(World->GetAuthGameMode());
    if (!GM) return;

    float X = PanelMarginX;
    float Y = PanelMarginY + LineHeight * 40;

    FColor BGColor(0, 0, 0, 180);
    DrawRect(BGColor, X, Y, PanelWidth, LineHeight * 5 + PanelPadding * 2);

    float TextX = X + PanelPadding;
    float TextY = Y + PanelPadding;

    DrawText(TEXT("=== ENGAGEMENT STATUS ==="), FColor::Yellow, TextX, TextY);
    TextY += LineHeight * 1.5f;

    DrawText(FString::Printf(TEXT("Engage Time:   %.2f s"), GM->EngagementTime), TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    if (GM->TargetMissile && GM->KKVInterceptor)
    {
        double Range = (GM->TargetMissile->GetECIPosition() - GM->KKVInterceptor->GetECIPosition()).Length();
        DrawText(FString::Printf(TEXT("Intercept Range: %.1f km"), Range / 1000.0), TextColor.ToFColor(true), TextX, TextY);
    }
}
