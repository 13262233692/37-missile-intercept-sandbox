#include "AerodynamicsComponent.h"
#include "MissileInterceptSandbox.h"

UAerodynamicsComponent::UAerodynamicsComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UAerodynamicsComponent::BeginPlay()
{
    Super::BeginPlay();
}

void UAerodynamicsComponent::Initialize(UISAtmosphereModel* InAtmosphereModel)
{
    AtmosphereModel = InAtmosphereModel;
}

void UAerodynamicsComponent::ComputeAngleOfAttackAndSideslip(
    const FVector3d& Velocity_Body,
    double& OutAlpha,
    double& OutBeta) const
{
    double Vx = Velocity_Body.X;
    double Vy = Velocity_Body.Y;
    double Vz = Velocity_Body.Z;
    double Vxz = FMath::Sqrt(Vx * Vx + Vz * Vz);

    if (Vxz < 0.01)
    {
        OutAlpha = 0.0;
        OutBeta = 0.0;
        return;
    }

    OutAlpha = FMath::Atan2(Vy, Vxz);
    OutBeta = FMath::Asin(FMath::Clamp(-Vz / FMath::Sqrt(Vx * Vx + Vy * Vy + Vz * Vz), -1.0, 1.0));
}

double UAerodynamicsComponent::ComputeWaveDragCoefficient(double Mach, double AltitudeMeters) const
{
    if (Mach < 0.8) return 0.0;

    double CdWave = 0.0;

    if (Mach < 1.2)
    {
        double TransonicRamp = (Mach - 0.8) / 0.4;
        double CdPeak = 0.5 / FMath::Pow(FMath::Tan(FMath::DegreesToRadians(NoseConeHalfAngle)), 2.0) * 0.25;
        CdWave = TransonicRamp * FMath::Min(CdPeak, 1.5);
    }
    else
    {
        double CdSupersonicPeak = 0.5 / FMath::Pow(FMath::Tan(FMath::DegreesToRadians(NoseConeHalfAngle)), 2.0) * 0.25;
        CdSupersonicPeak = FMath::Min(CdSupersonicPeak, 1.5);
        CdWave = CdSupersonicPeak / FMath::Pow(Mach, 1.5);

        if (Mach > 5.0)
        {
            double HypersonicCorrection = 1.0 + 1.0 / (Mach * Mach);
            CdWave *= HypersonicCorrection;
        }
    }

    if (AltitudeMeters > 80000.0)
    {
        double KnudsenFactor = FMath::Exp(-(AltitudeMeters - 80000.0) / 40000.0);
        CdWave *= (1.0 + (1.0 - KnudsenFactor) * 0.5);
    }

    return CdWave;
}

double UAerodynamicsComponent::ComputeSkinFrictionDrag(double Mach, double ReynoldsNumber) const
{
    double Cf = 0.0;

    if (ReynoldsNumber < 1.0) return 0.0;

    if (ReynoldsNumber < 5.0e5)
    {
        Cf = 1.328 / FMath::Sqrt(ReynoldsNumber);
    }
    else
    {
        Cf = 0.455 / FMath::Pow(FMath::Loge(ReynoldsNumber), 2.58);
    }

    if (Mach > 1.0)
    {
        double MachCorrection = 1.0 / FMath::Pow(1.0 + 0.2 * Mach * Mach, 0.467);
        Cf *= MachCorrection;
    }

    double WettedRatio = 1.0 + 1.0 / FinenessRatio;
    double CdFriction = Cf * WettedRatio * (M_PI * ReferenceLength * ReferenceSpan * 0.5) / ReferenceArea;

    return CdFriction;
}

double UAerodynamicsComponent::ComputeLiftCoefficient(double Mach, double Alpha) const
{
    double CL = 0.0;
    double AlphaDeg = FMath::RadiansToDegrees(Alpha);

    double ClAlpha = 2.0 * M_PI;

    if (Mach < 0.8)
    {
        ClAlpha = 2.0 * M_PI / FMath::Sqrt(1.0 - Mach * Mach);
    }
    else if (Mach < 1.2)
    {
        double BetaTrans = FMath::Sqrt(FMath::Abs(Mach * Mach - 1.0));
        ClAlpha = 2.0 * M_PI / FMath::Max(BetaTrans, 0.1);
    }
    else
    {
        ClAlpha = 4.0 / FMath::Sqrt(Mach * Mach - 1.0);
    }

    CL = ClAlpha * Alpha;

    double StallAlpha = 15.0;
    if (FMath::Abs(AlphaDeg) > StallAlpha)
    {
        double Excess = FMath::Abs(AlphaDeg) - StallAlpha;
        double StallFactor = 1.0 - 0.8 * FMath::Min(Excess / 20.0, 1.0);
        CL *= StallFactor;
    }

    return CL;
}

FAeroForces UAerodynamicsComponent::ComputeAerodynamicForces(
    const FVector3d& Velocity_World,
    const FQuat4d& Orientation,
    double AltitudeMeters)
{
    FAeroForces Forces;

    if (!AtmosphereModel)
    {
        return Forces;
    }

    double VelocityMag = Velocity_World.Length();
    if (VelocityMag < 0.01)
    {
        return Forces;
    }

    CurrentAtmosphere = AtmosphereModel->GetAtmosphereAtAltitude(AltitudeMeters);

    if (CurrentAtmosphere.Density < 1e-12)
    {
        return Forces;
    }

    Forces.MachNumber = AtmosphereModel->ComputeMachNumber(VelocityMag, AltitudeMeters);
    Forces.DynamicPressure = 0.5 * CurrentAtmosphere.Density * VelocityMag * VelocityMag;

    FVector3d Velocity_Body = Orientation.Inverse() * Velocity_World;

    double Alpha = 0.0, Beta = 0.0;
    ComputeAngleOfAttackAndSideslip(Velocity_Body, Alpha, Beta);
    Forces.AngleOfAttack = Alpha;
    Forces.SideslipAngle = Beta;

    double VelMagBody = Velocity_Body.Length();
    if (VelMagBody < 0.01) return Forces;

    Forces.ReynoldsNumber = CurrentAtmosphere.Density * VelMagBody * ReferenceLength / CurrentAtmosphere.DynamicViscosity;

    double CdWave = ComputeWaveDragCoefficient(Forces.MachNumber, AltitudeMeters);
    double CdFriction = ComputeSkinFrictionDrag(Forces.MachNumber, Forces.ReynoldsNumber);
    double CdBase = 0.15;
    double CdInduced = 0.0;

    double CL = ComputeLiftCoefficient(Forces.MachNumber, Alpha);
    double AR = ReferenceSpan * ReferenceSpan / ReferenceArea;
    double OswaldE = 0.7;
    if (AR > 0.0 && OswaldE > 0.0)
    {
        CdInduced = CL * CL / (M_PI * AR * OswaldE);
    }

    double CdTotal = CdBase + CdWave + CdFriction + CdInduced;
    Forces.DragCoefficient = CdTotal;
    Forces.LiftCoefficient = CL;

    double Q_S = Forces.DynamicPressure * ReferenceArea;

    FVector3d DragDir_Body = -Velocity_Body.GetSafeNormal();
    Forces.DragForce_Body = CdTotal * Q_S * DragDir_Body;

    FVector3d Forward_Body(1.0, 0.0, 0.0);
    FVector3d Up_Body(0.0, 1.0, 0.0);
    FVector3d VelocityNormal = Velocity_Body.GetSafeNormal();
    FVector3d LiftDir_Body = FVector3d::CrossProduct(VelocityNormal, Forward_Body);
    double LiftDirMag = LiftDir_Body.Length();
    if (LiftDirMag > 0.001)
    {
        LiftDir_Body /= LiftDirMag;
        LiftDir_Body *= FMath::Sign(FVector3d::DotProduct(LiftDir_Body, Up_Body));
    }
    else
    {
        LiftDir_Body = Up_Body;
    }
    Forces.LiftForce_Body = CL * Q_S * LiftDir_Body;

    double CyBeta = -1.0;
    Forces.SideForce_Body = FVector3d(0.0, 0.0, CyBeta * Beta * Q_S);

    Forces.TotalForce_Body = Forces.DragForce_Body + Forces.LiftForce_Body + Forces.SideForce_Body;
    Forces.TotalForce_World = TransformBodyToWorld(Forces.TotalForce_Body, Orientation);

    LastAeroForces = Forces;
    return Forces;
}

FMomentForces UAerodynamicsComponent::ComputeAerodynamicMoments(
    const FVector3d& AngularVelocity_Body,
    const FAeroForces& AeroForces)
{
    FMomentForces Moments;

    double Q_S_L = AeroForces.DynamicPressure * ReferenceArea * ReferenceLength;
    double Q_S_B = AeroForces.DynamicPressure * ReferenceArea * ReferenceSpan;

    double q = AngularVelocity_Body.Y;
    double r = AngularVelocity_Body.Z;
    double p = AngularVelocity_Body.X;

    double PitchMomentScalar = (CmAlpha * AeroForces.AngleOfAttack + Cmq * q * ReferenceLength / (2.0 * FMath::Max(AeroForces.DynamicPressure / (0.5 * 1.225 + 1e-10), 1.0))) * Q_S_L;
    Moments.PitchMoment_Body = FVector3d(0.0, PitchMomentScalar, 0.0);

    double YawMomentScalar = (CnBeta * AeroForces.SideslipAngle + Cnr * r * ReferenceLength / (2.0 * FMath::Max(AeroForces.DynamicPressure / (0.5 * 1.225 + 1e-10), 1.0))) * Q_S_L;
    Moments.YawMoment_Body = FVector3d(0.0, 0.0, YawMomentScalar);

    double RollMomentScalar = (ClRollDamping * AeroForces.SideslipAngle + Clp * p * ReferenceSpan / (2.0 * FMath::Max(AeroForces.DynamicPressure / (0.5 * 1.225 + 1e-10), 1.0))) * Q_S_B;
    Moments.RollMoment_Body = FVector3d(RollMomentScalar, 0.0, 0.0);

    Moments.TotalMoment_Body = Moments.PitchMoment_Body + Moments.YawMoment_Body + Moments.RollMoment_Body;

    LastMoments = Moments;
    return Moments;
}

FVector3d UAerodynamicsComponent::TransformBodyToWorld(const FVector3d& BodyVec, const FQuat4d& Orientation) const
{
    return Orientation * BodyVec;
}

void UAerodynamicsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}
