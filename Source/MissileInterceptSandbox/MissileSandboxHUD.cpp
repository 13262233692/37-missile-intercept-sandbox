#include "MissileSandboxHUD.h"
#include "MissilePawn.h"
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
    if (!TrackedMissile) return;

    if (bShowOrbital) DrawOrbitalPanel();
    if (bShowAtmosphere) DrawAtmospherePanel();
    if (bShowForces) DrawForcesPanel();
    DrawTelemetryPanel();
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

    FString TimeStr = FString::Printf(TEXT("Mission Time:  %.2f s"), TrackedMissile->MissionTime);
    DrawText(TimeStr, TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    FString MassStr = FString::Printf(TEXT("Mass:          %.1f kg"), TrackedMissile->CurrentMass);
    DrawText(MassStr, TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    FString ThrustStr = TrackedMissile->bIsThrusting
        ? FString::Printf(TEXT("Thrust:        ACTIVE (%.0f N)"), TrackedMissile->ThrustForce)
        : TEXT("Thrust:        COAST");
    DrawText(ThrustStr, TrackedMissile->bIsThrusting ? FColor::Green : FColor::Gray, TextX, TextY);
    TextY += LineHeight;

    FString AltStr = FString::Printf(TEXT("Altitude:      %.1f m (%.1f km)"), TrackedMissile->Altitude, TrackedMissile->Altitude / 1000.0);
    DrawText(AltStr, TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    FString SpeedStr = FString::Printf(TEXT("Speed:         %.1f m/s (%.1f km/s)"), TrackedMissile->Speed, TrackedMissile->Speed / 1000.0);
    DrawText(SpeedStr, TextColor.ToFColor(true), TextX, TextY);
    TextY += LineHeight;

    FString MachStr = FString::Printf(TEXT("Mach:          %.2f"), TrackedMissile->MachNumber);
    DrawText(MachStr, TrackedMissile->MachNumber > 5.0 ? FColor::Red : TextColor.ToFColor(true), TextX, TextY);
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
