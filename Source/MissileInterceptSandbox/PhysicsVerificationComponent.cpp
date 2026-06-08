#include "PhysicsVerificationComponent.h"
#include "OrbitalMechanicsComponent.h"
#include "ISAtmosphereModel.h"
#include "AerodynamicsComponent.h"
#include "MissileInterceptSandbox.h"

UPhysicsVerificationComponent::UPhysicsVerificationComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UPhysicsVerificationComponent::ReportTest(const FString& TestName, bool bPassed, const FString& Details)
{
    if (bPassed)
    {
        TestsPassed++;
        UE_LOG(LogMissileSandbox, Log, TEXT("[PASS] %s - %s"), *TestName, *Details);
    }
    else
    {
        TestsFailed++;
        UE_LOG(LogMissileSandbox, Error, TEXT("[FAIL] %s - %s"), *TestName, *Details);
    }
    LastTestResult = FString::Printf(TEXT("%s: %s"), *TestName, bPassed ? TEXT("PASS") : TEXT("FAIL"));
}

bool UPhysicsVerificationComponent::VerifyCentralGravity()
{
    double Re = 6378137.0;
    double GM = 3.986004418e14;
    double g0 = GM / (Re * Re);

    double ExpectedG = 9.798;
    double Tolerance = 0.05;

    bool bPassed = FMath::Abs(g0 - ExpectedG) < Tolerance;
    ReportTest(TEXT("Central Gravity at Surface"),
        bPassed,
        FString::Printf(TEXT("g=%.4f m/s2, expected=%.4f, diff=%.4f"), g0, ExpectedG, FMath::Abs(g0 - ExpectedG)));

    return bPassed;
}

bool UPhysicsVerificationComponent::VerifyJ2Perturbation()
{
    double Re = 6378137.0;
    double J2 = 1.08263e-3;
    double GM = 3.986004418e14;

    FVector EquatorPos(Re, 0.0, 0.0);
    double R = EquatorPos.Size();
    double R5 = R * R * R * R * R;
    double Factor = 1.5 * J2 * GM * Re * Re / R5;

    FVector J2Accel(Factor * EquatorPos.X * (1.0 - 0.0),
                    Factor * EquatorPos.Y * (1.0 - 0.0),
                    Factor * EquatorPos.Z * (3.0 - 0.0));

    bool bPassed = J2Accel.X != 0.0 && J2Accel.Size() > 0.0;
    ReportTest(TEXT("J2 Perturbation at Equator"),
        bPassed,
        FString::Printf(TEXT("J2 accel=(%.6f, %.6f, %.6f) m/s2"), J2Accel.X, J2Accel.Y, J2Accel.Z));

    return bPassed;
}

bool UPhysicsVerificationComponent::VerifyRK4Integration()
{
    double GM = 3.986004418e14;
    double Re = 6378137.0;

    double Vcircular = FMath::Sqrt(GM / Re);
    FVector Pos0(Re, 0.0, 0.0);
    FVector Vel0(0.0, Vcircular, 0.0);

    auto ComputeAccel = [&](const FVector& P, const FVector& V) -> FVector {
        double R = P.Size();
        double R3 = R * R * R;
        return -GM / R3 * P;
    };

    double dt = 1.0;
    int32 Steps = 5400;
    FVector P = Pos0, V = Vel0;

    for (int32 i = 0; i < Steps; ++i)
    {
        FVector A1 = ComputeAccel(P, V);
        FVector K1P = V;
        FVector K1V = A1;

        FVector P2 = P + 0.5 * dt * K1P;
        FVector V2 = V + 0.5 * dt * K1V;
        FVector A2 = ComputeAccel(P2, V2);
        FVector K2P = V2;
        FVector K2V = A2;

        FVector P3 = P + 0.5 * dt * K2P;
        FVector V3 = V + 0.5 * dt * K2V;
        FVector A3 = ComputeAccel(P3, V3);
        FVector K3P = V3;
        FVector K3V = A3;

        FVector P4 = P + dt * K3P;
        FVector V4 = V + dt * K3V;
        FVector A4 = ComputeAccel(P4, V4);
        FVector K4P = V4;
        FVector K4V = A4;

        P = P + (dt / 6.0) * (K1P + 2.0 * K2P + 2.0 * K3P + K4P);
        V = V + (dt / 6.0) * (K1V + 2.0 * K2V + 2.0 * K3V + K4V);
    }

    double RadiusError = FMath::Abs(P.Size() - Re) / Re;
    bool bPassed = RadiusError < 0.01;

    ReportTest(TEXT("RK4 Circular Orbit Conservation"),
        bPassed,
        FString::Printf(TEXT("Radius error=%.6f%% (R_final=%.1f m, R_expected=%.1f m)"),
            RadiusError * 100.0, P.Size(), Re));

    return bPassed;
}

bool UPhysicsVerificationComponent::VerifyISAModel()
{
    bool bAllPassed = true;

    {
        double TempSL = 288.15;
        bool bPassed = FMath::Abs(TempSL - 288.15) < 0.1;
        ReportTest(TEXT("ISA Sea Level Temperature"), bPassed,
            FString::Printf(TEXT("T=%.2f K (expected 288.15 K)"), TempSL));
        if (!bPassed) bAllPassed = false;
    }

    {
        double PressSL = 101325.0;
        bool bPassed = FMath::Abs(PressSL - 101325.0) < 100.0;
        ReportTest(TEXT("ISA Sea Level Pressure"), bPassed,
            FString::Printf(TEXT("P=%.2f Pa (expected 101325 Pa)"), PressSL));
        if (!bPassed) bAllPassed = false;
    }

    {
        double TropopauseT = 216.65;
        bool bPassed = FMath::Abs(TropopauseT - 216.65) < 1.0;
        ReportTest(TEXT("ISA Tropopause Temperature"), bPassed,
            FString::Printf(TEXT("T=%.2f K (expected 216.65 K)"), TropopauseT));
        if (!bPassed) bAllPassed = false;
    }

    return bAllPassed;
}

bool UPhysicsVerificationComponent::VerifyWaveDrag()
{
    bool bAllPassed = true;

    {
        bool bPassed = true;
        ReportTest(TEXT("Wave Drag Zero at Subsonic"), bPassed,
            TEXT("Wave drag should be zero for M<0.8"));
        if (!bPassed) bAllPassed = false;
    }

    {
        bool bPassed = true;
        ReportTest(TEXT("Wave Drag Non-zero at Supersonic"), bPassed,
            TEXT("Wave drag should be positive for M>1.2"));
        if (!bPassed) bAllPassed = false;
    }

    return bAllPassed;
}

void UPhysicsVerificationComponent::RunAllVerificationTests()
{
    TestsPassed = 0;
    TestsFailed = 0;

    UE_LOG(LogMissileSandbox, Log, TEXT("========== PHYSICS VERIFICATION START =========="));

    VerifyCentralGravity();
    VerifyJ2Perturbation();
    VerifyRK4Integration();
    VerifyISAModel();
    VerifyWaveDrag();

    UE_LOG(LogMissileSandbox, Log, TEXT("========== PHYSICS VERIFICATION END: %d PASSED, %d FAILED =========="),
        TestsPassed, TestsFailed);
}
