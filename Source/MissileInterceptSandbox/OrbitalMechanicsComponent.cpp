#include "OrbitalMechanicsComponent.h"
#include "MissileInterceptSandbox.h"

UOrbitalMechanicsComponent::UOrbitalMechanicsComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
    ExternalAcceleration = FVector::ZeroVector;
}

void UOrbitalMechanicsComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UOrbitalMechanicsComponent::InitializeState(const FVector& InitialPositionECI, const FVector& InitialVelocityECI, double InitialMass)
{
    CurrentState.Position_ECI = InitialPositionECI;
    CurrentState.Velocity_ECI = InitialVelocityECI;
    CurrentState.Acceleration_ECI = FVector::ZeroVector;
    CurrentState.Mass = InitialMass;
}

FVector UOrbitalMechanicsComponent::ComputeCentralGravity(const FVector& Position) const
{
    double R = Position.Size();
    if (R < 1.0) return FVector::ZeroVector;

    double R3 = R * R * R;
    return -EarthGravitationalParameter / R3 * Position;
}

FVector UOrbitalMechanicsComponent::ComputeJ2Perturbation(const FVector& Position) const
{
    double R = Position.Size();
    if (R < 1.0) return FVector::ZeroVector;

    double R2 = R * R;
    double R5 = R2 * R2 * R;
    double Z2 = Position.Z * Position.Z;
    double Factor = 1.5 * J2Coefficient * EarthGravitationalParameter * EarthEquatorialRadius * EarthEquatorialRadius / R5;
    double Z2OverR2 = Z2 / R2;

    double Ax = Factor * Position.X * (1.0 - 5.0 * Z2OverR2);
    double Ay = Factor * Position.Y * (1.0 - 5.0 * Z2OverR2);
    double Az = Factor * Position.Z * (3.0 - 5.0 * Z2OverR2);

    return FVector(Ax, Ay, Az);
}

FVector UOrbitalMechanicsComponent::ComputeCoriolisAcceleration(const FVector& Velocity) const
{
    FVector OmegaVec(0.0, 0.0, EarthRotationRate);
    return -2.0 * FVector::CrossProduct(OmegaVec, Velocity);
}

FVector UOrbitalMechanicsComponent::ComputeCentrifugalAcceleration(const FVector& Position) const
{
    FVector OmegaVec(0.0, 0.0, EarthRotationRate);
    return -FVector::CrossProduct(OmegaVec, FVector::CrossProduct(OmegaVec, Position));
}

FVector UOrbitalMechanicsComponent::ComputeTotalAcceleration(const FVector& Position, const FVector& Velocity) const
{
    FVector Accel = ComputeCentralGravity(Position);

    if (bEnableJ2Perturbation)
    {
        Accel += ComputeJ2Perturbation(Position);
    }

    if (bEnableCoriolis)
    {
        Accel += ComputeCoriolisAcceleration(Velocity);
    }

    if (bEnableCentrifugal)
    {
        Accel += ComputeCentrifugalAcceleration(Position);
    }

    Accel += ExternalAcceleration;

    return Accel;
}

void UOrbitalMechanicsComponent::RK4Step(double dt)
{
    FVector P0 = CurrentState.Position_ECI;
    FVector V0 = CurrentState.Velocity_ECI;

    FVector A1 = ComputeTotalAcceleration(P0, V0);
    FVector K1V = A1;
    FVector K1P = V0;

    FVector P2 = P0 + 0.5 * dt * K1P;
    FVector V2 = V0 + 0.5 * dt * K1V;
    FVector A2 = ComputeTotalAcceleration(P2, V2);
    FVector K2V = A2;
    FVector K2P = V2;

    FVector P3 = P0 + 0.5 * dt * K2P;
    FVector V3 = V0 + 0.5 * dt * K2V;
    FVector A3 = ComputeTotalAcceleration(P3, V3);
    FVector K3V = A3;
    FVector K3P = V3;

    FVector P4 = P0 + dt * K3P;
    FVector V4 = V0 + dt * K3V;
    FVector A4 = ComputeTotalAcceleration(P4, V4);
    FVector K4V = A4;
    FVector K4P = V4;

    CurrentState.Position_ECI = P0 + (dt / 6.0) * (K1P + 2.0 * K2P + 2.0 * K3P + K4P);
    CurrentState.Velocity_ECI = V0 + (dt / 6.0) * (K1V + 2.0 * K2V + 2.0 * K3V + K4V);
    CurrentState.Acceleration_ECI = ComputeTotalAcceleration(CurrentState.Position_ECI, CurrentState.Velocity_ECI);
}

void UOrbitalMechanicsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (DeltaTime <= 0.0f) return;

    double SubDt = static_cast<double>(DeltaTime) / static_cast<double>(RK4SubSteps);

    for (int32 i = 0; i < RK4SubSteps; ++i)
    {
        RK4Step(SubDt);
    }

    CurrentAltitude = GetAltitudeAboveEllipsoid(CurrentState.Position_ECI);
    CurrentSpeed = CurrentState.Velocity_ECI.Size();
    GravitationalAccelMag = CurrentState.Acceleration_ECI.Size();
}

FVector UOrbitalMechanicsComponent::GetGravityAcceleration(const FVector& Position) const
{
    return ComputeCentralGravity(Position);
}

double UOrbitalMechanicsComponent::GetGeocentricRadius(const FVector& PositionECI) const
{
    return PositionECI.Size();
}

double UOrbitalMechanicsComponent::GetAltitudeAboveEllipsoid(const FVector& PositionECI) const
{
    double X = PositionECI.X;
    double Y = PositionECI.Y;
    double Z = PositionECI.Z;

    double A = EarthEquatorialRadius;
    double E2 = 2.0 * J2Coefficient * (3.0 / 2.0);
    double B = A * FMath::Sqrt(1.0 - E2);

    double P = FMath::Sqrt(X * X + Y * Y);
    double Theta = FMath::Atan2(Z * A, P * B);

    double SinTheta = FMath::Sin(Theta);
    double CosTheta = FMath::Cos(Theta);

    double GeodeticLat = FMath::Atan2(Z + E2 * B * SinTheta * SinTheta * SinTheta,
                                       P - E2 * A * CosTheta * CosTheta * CosTheta);

    double SinLat = FMath::Sin(GeodeticLat);
    double CosLat = FMath::Cos(GeodeticLat);
    double N = A / FMath::Sqrt(1.0 - E2 * SinLat * SinLat);

    double Alt = P / CosLat - N;
    return Alt;
}
