#include "MissilePawn.h"
#include "MissileInterceptSandbox.h"
#include "DrawDebugHelpers.h"
#include "NiagaraFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"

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

    AngularVelocity_Body = FVector3d::ZeroVector;
    PreviousVelocity_ECI = FVector3d::ZeroVector;
    FloatingOrigin_World = FVector3d::ZeroVector;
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
    const FVector3d& LaunchPositionECI,
    const FVector3d& LaunchVelocityECI,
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

    FloatingOrigin_World = LaunchPositionECI * ECIToWorldScale;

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

    FQuat4d CurrentOrientation = GetOrientationFromECI();
    FVector3d ThrustDir_World = CurrentOrientation * ThrustDirection_Body;
    FVector3d ThrustAccel = (ThrustForce / CurrentMass) * ThrustDir_World;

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
    Speed = State.Velocity_ECI.Length();

    FQuat4d Orientation = GetOrientationFromECI();
    CurrentAeroForces = Aerodynamics->ComputeAerodynamicForces(State.Velocity_ECI, Orientation, Altitude);
    CurrentMoments = Aerodynamics->ComputeAerodynamicMoments(AngularVelocity_Body, CurrentAeroForces);

    if (!bIsThrusting)
    {
        OrbitalMechanics->SetExternalAcceleration(CurrentAeroForces.TotalForce_World / CurrentMass);
    }
    else
    {
        FQuat4d CurrentOrientation = GetOrientationFromECI();
        FVector3d ThrustDir_World = CurrentOrientation * ThrustDirection_Body;
        FVector3d TotalAccel = (ThrustForce / CurrentMass) * ThrustDir_World + CurrentAeroForces.TotalForce_World / CurrentMass;
        OrbitalMechanics->SetExternalAcceleration(TotalAccel);
    }

    if (CurrentMoments.TotalMoment_Body.SquaredLength() > 0.01 && CurrentMass > 0.0)
    {
        double Ixx = CurrentMass * 100.0;
        double Iyy = CurrentMass * 5000.0;
        double Izz = CurrentMass * 5000.0;

        FVector3d AngularAccel(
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

void AMissilePawn::CheckAndRebaseOrigin()
{
    FVector3d ECIWorld = OrbitalMechanics->GetCurrentState().Position_ECI * ECIToWorldScale;
    FVector3d DeltaFromOrigin = ECIWorld - FloatingOrigin_World;
    double DistFromOrigin = DeltaFromOrigin.Length();

    if (DistFromOrigin > RebaseRadius)
    {
        FloatingOrigin_World = ECIWorld;

        UE_LOG(LogMissileSandbox, Verbose, TEXT("Origin rebased at dist=%.1f from origin"), DistFromOrigin);
    }
}

FVector AMissilePawn::ECIWorldToWorldPos(const FVector3d& ECIWorld) const
{
    FVector3d RelativeWorld = ECIWorld - FloatingOrigin_World;
    return FVector(static_cast<float>(RelativeWorld.X),
                   static_cast<float>(RelativeWorld.Y),
                   static_cast<float>(RelativeWorld.Z));
}

FQuat AMissilePawn::WorldQuatFromOrientation(const FQuat4d& Orientation) const
{
    return FQuat(static_cast<float>(Orientation.X),
                 static_cast<float>(Orientation.Y),
                 static_cast<float>(Orientation.Z),
                 static_cast<float>(Orientation.W));
}

void AMissilePawn::UpdateVisuals()
{
    if (!OrbitalMechanics) return;

    const FMissileState& State = OrbitalMechanics->GetCurrentState();

    FVector3d ECIWorld = State.Position_ECI * ECIToWorldScale;
    FVector RenderPos = ECIWorldToWorldPos(ECIWorld);
    FQuat4d Orientation = GetOrientationFromECI();
    FQuat RenderQuat = WorldQuatFromOrientation(Orientation);

    SetActorLocationAndRotation(RenderPos, RenderQuat);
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

    FVector3d ECIWorld = OrbitalMechanics->GetCurrentState().Position_ECI * ECIToWorldScale;
    FVector RenderPos = ECIWorldToWorldPos(ECIWorld);

    DrawDebugPoint(
        GetWorld(),
        RenderPos,
        4.0f,
        TrajectoryColor,
        true,
        TrajectoryDrawDuration
    );
}

FVector3d AMissilePawn::GetECIPosition() const
{
    if (!OrbitalMechanics) return FVector3d::ZeroVector;
    return OrbitalMechanics->GetCurrentState().Position_ECI;
}

FVector3d AMissilePawn::GetECIVelocity() const
{
    if (!OrbitalMechanics) return FVector3d::ZeroVector;
    return OrbitalMechanics->GetCurrentState().Velocity_ECI;
}

FQuat4d AMissilePawn::GetOrientationFromECI() const
{
    if (!OrbitalMechanics) return FQuat4d::Identity;

    const FMissileState& State = OrbitalMechanics->GetCurrentState();
    FVector3d VelocityDir = State.Velocity_ECI;
    double VelMag = VelocityDir.Length();

    if (VelMag < 1.0)
    {
        return FQuat4d::Identity;
    }

    VelocityDir /= VelMag;
    FVector3d Up(0.0, 0.0, 1.0);

    if (FMath::Abs(FVector3d::DotProduct(VelocityDir, Up)) > 0.999)
    {
        Up = FVector3d(0.0, 1.0, 0.0);
    }

    FVector3d Right = FVector3d::CrossProduct(VelocityDir, Up).GetSafeNormal();
    Up = FVector3d::CrossProduct(Right, VelocityDir).GetSafeNormal();

    FMatrix RotMatrix(
        FVector(VelocityDir.X, VelocityDir.Y, VelocityDir.Z),
        FVector(Up.X, Up.Y, Up.Z),
        FVector(Right.X, Right.Y, Right.Z),
        FVector::ZeroVector
    );

    FQuat4d ResultQuat(RotMatrix.ToQuat());
    ResultQuat.Normalize();
    return ResultQuat;
}

void AMissilePawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!bIsLaunched) return;

    MissionTime += DeltaTime;

    UpdatePropulsion(DeltaTime);
    UpdatePhysicsCoupling(DeltaTime);
    CheckAndRebaseOrigin();
    UpdateVisuals();
    UpdateExhaustEffect();
    DrawDebugTrajectory();
}

void AMissilePawn::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
}
