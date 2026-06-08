#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "OrbitalMechanicsComponent.generated.h"

USTRUCT(BlueprintType)
struct FMissileState
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital")
    FVector3d Position_ECI = FVector3d::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital")
    FVector3d Velocity_ECI = FVector3d::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital")
    FVector3d Acceleration_ECI = FVector3d::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital")
    double Mass = 30000.0;
};

UCLASS(ClassGroup = (MissileSandbox), meta = (BlueprintSpawnableComponent))
class MISSILEINTERCEPTSANDBOX_API UOrbitalMechanicsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UOrbitalMechanicsComponent();

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    void InitializeState(const FVector3d& InitialPositionECI, const FVector3d& InitialVelocityECI, double InitialMass);

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    const FMissileState& GetCurrentState() const { return CurrentState; }

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    FVector3d GetGravityAcceleration(const FVector3d& Position) const;

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    double GetAltitudeAboveEllipsoid(const FVector3d& PositionECI) const;

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    double GetGeocentricRadius(const FVector3d& PositionECI) const;

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    void SetExternalAcceleration(const FVector3d& Accel) { ExternalAcceleration = Accel; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital|Constants")
    double EarthEquatorialRadius = 6378137.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital|Constants")
    double EarthGravitationalParameter = 3.986004418e14;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital|Constants")
    double J2Coefficient = 1.08263e-3;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital|Constants")
    double EarthRotationRate = 7.2921159e-5;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital|Integration")
    int32 RK4SubSteps = 4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital|Integration")
    bool bEnableJ2Perturbation = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital|Integration")
    bool bEnableCoriolis = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital|Integration")
    bool bEnableCentrifugal = true;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Orbital|Debug")
    double CurrentAltitude = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Orbital|Debug")
    double CurrentSpeed = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Orbital|Debug")
    double GravitationalAccelMag = 0.0;

protected:
    virtual void BeginPlay() override;

private:
    FMissileState CurrentState;
    FVector3d ExternalAcceleration;

    FVector3d ComputeTotalAcceleration(const FVector3d& Position, const FVector3d& Velocity) const;
    FVector3d ComputeCentralGravity(const FVector3d& Position) const;
    FVector3d ComputeJ2Perturbation(const FVector3d& Position) const;
    FVector3d ComputeCoriolisAcceleration(const FVector3d& Velocity) const;
    FVector3d ComputeCentrifugalAcceleration(const FVector3d& Position) const;

    void RK4Step(double dt);
};
