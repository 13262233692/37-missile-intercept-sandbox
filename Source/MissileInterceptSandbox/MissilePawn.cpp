#include "MissilePawn.h"
#include "MissileInterceptSandbox.h"
#include "DrawDebugHelpers.h"
#include "NiagaraFunctionLibrary.h"

AMissilePawn::AMissilePawn()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;

    OrbitalMechanics = CreateDefaultSubobject<UOrbitalMechanicsComponent>(TEXT("OrbitalMechanics"));
    Aerodynamics = CreateDefaultSubobject<UAerodynamicsComponent>(TEXT("Aerodynamics"));
    AtmosphereModel = CreateDefaultSubobject<UISAtmosphereModel>(TEXT("AtmosphereModel"));
    ExhaustEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ExhaustEffect"));

    ExhaustEffect->SetupAttachment(RootComponent);
    ExhaustEffect->bAutoActivate = false;

    AngularVelocity_Body = FVector::ZeroVector;
    PreviousVelocity_ECI = FVector::ZeroVector;
}

void AMissilePawn::BeginPlay()
{
    Super::BeginPlay();

    if (Aerodynamics && AtmosphereModel)
    {
        Aerodynamics->Initialize(AtmosphereModel);
    }
}

void AMissilePawn::LaunchMissile(
    const FVector& LaunchPositionECI,
    const FVector& LaunchVelocityECI,
    double InitialMass,
    double InThrustForce,
    double InBurnDuration,
    double InSpecificImpulse)
{
    if (OrbitalMechanics)
    {
        OrbitalMechanics->InitializeState(LaunchPositionECI, LaunchVelocityECI, InitialMass);
    }

    CurrentMass = InitialMass;
    ThrustForce = InThrustForce;
    BurnDuration = InBurnDuration;
    SpecificImpulse = InSpecificImpulse;
    ExhaustVelocity = SpecificImpulse * 9.80665;

    if (BurnDuration > 0.0 && ThrustForce > 0.0)
    {
        MassFlowRate = ThrustForce / ExhaustVelocity;
    }

    bIsLaunched = true;
    bIsThrusting = true;
    MissionTime = 0.0;
    PreviousVelocity_ECI = LaunchVelocityECI;

    if (ExhaustEffect)
    {
        ExhaustEffect->Activate(true);
    }

    UE_LOG(LogMissileSandbox, Log, TEXT("Missile launched: Mass=%.1f kg, Thrust=%.1f N, Burn=%.1f s, Isp=%.1f s"),
        InitialMass, InThrustForce, InBurnDuration, InSpecificImpulse);
}

void AMissilePawn::UpdatePropulsion(double DeltaTime)
{
    if (!bIsThrusting) return;

    if (MissionTime >= BurnDuration)
    {
        bIsThrusting = false;
        ThrustForce = 0.0;
        if (ExhaustEffect)
        {
            ExhaustEffect->Deactivate();
        }
        UE_LOG(LogMissileSandbox, Log, TEXT("Motor burnout at t=%.2f s, remaining mass=%.1f kg"), MissionTime, CurrentMass);
        return;
    }

    double MassConsumed = MassFlowRate * DeltaTime;
    CurrentMass = FMath::Max(CurrentMass - MassConsumed, 500.0);

    FQuat CurrentOrientation = GetWorldOrientationFromECI();
    FVector ThrustDir_World = CurrentOrientation * ThrustDirection_Body;
    FVector ThrustAccel = (ThrustForce / CurrentMass) * ThrustDir_World;

    if (OrbitalMechanics)
    {
        OrbitalMechanics->SetExternalAcceleration(ThrustAccel);
    }
}

void AMissilePawn::UpdatePhysicsCoupling(double DeltaTime)
{
    if (!OrbitalMechanics || !Aerodynamics) return;

    const FMissileState& State = OrbitalMechanics->GetCurrentState();
    Altitude = OrbitalMechanics->GetAltitudeAboveEllipsoid(State.Position_ECI);
    Speed = State.Velocity_ECI.Size();

    FQuat Orientation = GetWorldOrientationFromECI();
    CurrentAeroForces = Aerodynamics->ComputeAerodynamicForces(State.Velocity_ECI, Orientation, Altitude);
    CurrentMoments = Aerodynamics->ComputeAerodynamicMoments(AngularVelocity_Body, CurrentAeroForces);

    if (!bIsThrusting)
    {
        OrbitalMechanics->SetExternalAcceleration(CurrentAeroForces.TotalForce_World / CurrentMass);
    }
    else
    {
        FQuat CurrentOrientation = GetWorldOrientationFromECI();
        FVector ThrustDir_World = CurrentOrientation * ThrustDirection_Body;
        FVector TotalAccel = (ThrustForce / CurrentMass) * ThrustDir_World + CurrentAeroForces.TotalForce_World / CurrentMass;
        OrbitalMechanics->SetExternalAcceleration(TotalAccel);
    }

    if (CurrentMoments.TotalMoment_Body.SizeSquared() > 0.01 && CurrentMass > 0.0)
    {
        double Ixx = CurrentMass * 100.0;
        double Iyy = CurrentMass * 5000.0;
        double Izz = CurrentMass * 5000.0;

        FVector AngularAccel(
            CurrentMoments.TotalMoment_Body.X / Ixx,
            CurrentMoments.TotalMoment_Body.Y / Iyy,
            CurrentMoments.TotalMoment_Body.Z / Izz
        );

        AngularVelocity_Body += AngularAccel * DeltaTime;

        double DampingFactor = FMath::Exp(-0.5 * DeltaTime);
        AngularVelocity_Body *= DampingFactor;
    }

    MachNumber = AtmosphereModel ? AtmosphereModel->ComputeMachNumber(Speed, Altitude) : 0.0;
}

void AMissilePawn::UpdateVisuals()
{
    if (!OrbitalMechanics) return;

    const FMissileState& State = OrbitalMechanics->GetCurrentState();

    FVector WorldPos = GetWorldPositionFromECI();
    FQuat WorldQuat = GetWorldOrientationFromECI();

    SetActorLocationAndRotation(WorldPos, WorldQuat);
}

void AMissilePawn::UpdateExhaustEffect()
{
    if (!ExhaustEffect || !ExhaustEffect->IsActive()) return;

    float NormalizedThrust = 0.0f;
    if (bIsThrusting && ThrustForce > 0.0)
    {
        float MaxThrustRef = 1000000.0f;
        NormalizedThrust = FMath::Clamp(static_cast<float>(ThrustForce) / MaxThrustRef, 0.0f, 1.0f);
    }

    ExhaustEffect->SetFloatParameter(FName("ThrustLevel"), NormalizedThrust);

    if (Altitude > 0.0)
    {
        float AtmDensity = 0.0f;
        if (AtmosphereModel)
        {
            AtmDensity = static_cast<float>(AtmosphereModel->GetDensity(Altitude));
        }
        float NormalizedDensity = FMath::Clamp(AtmDensity / 1.225f, 0.0f, 1.0f);
        ExhaustEffect->SetFloatParameter(FName("AtmDensity"), NormalizedDensity);
    }
}

void AMissilePawn::DrawDebugTrajectory()
{
    if (!bDrawTrajectory) return;
    if (!OrbitalMechanics) return;

    const FMissileState& State = OrbitalMechanics->GetCurrentState();
    FVector WorldPos = GetWorldPositionFromECI();

    DrawDebugPoint(
        GetWorld(),
        WorldPos,
        4.0f,
        TrajectoryColor,
        true,
        TrajectoryDrawDuration
    );
}

FVector AMissilePawn::GetWorldPositionFromECI() const
{
    if (!OrbitalMechanics) return GetActorLocation();

    const FMissileState& State = OrbitalMechanics->GetCurrentState();
    return (State.Position_ECI - ECIOffset) * ECIToWorldScale;
}

FQuat AMissilePawn::GetWorldOrientationFromECI() const
{
    if (!OrbitalMechanics) return GetActorQuat();

    const FMissileState& State = OrbitalMechanics->GetCurrentState();
    FVector VelocityDir = State.Velocity_ECI;
    double VelMag = VelocityDir.Size();

    if (VelMag < 1.0)
    {
        return GetActorQuat();
    }

    VelocityDir /= VelMag;
    FVector Up(0.0, 0.0, 1.0);

    if (FMath::Abs(FVector::DotProduct(VelocityDir, Up)) > 0.999)
    {
        Up = FVector(0.0, 1.0, 0.0);
    }

    FVector Right = FVector::CrossProduct(VelocityDir, Up).GetSafeNormal();
    Up = FVector::CrossProduct(Right, VelocityDir).GetSafeNormal();

    FMatrix RotationMatrix(
        VelocityDir,
        Up,
        Right,
        FVector::ZeroVector
    );

    return RotationMatrix.ToQuat();
}

void AMissilePawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bIsLaunched) return;

    MissionTime += DeltaTime;

    UpdatePropulsion(DeltaTime);
    UpdatePhysicsCoupling(DeltaTime);
    UpdateVisuals();
    UpdateExhaustEffect();
    DrawDebugTrajectory();
}

void AMissilePawn::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
}
