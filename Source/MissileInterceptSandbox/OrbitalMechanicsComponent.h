#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "OrbitalMechanicsComponent.generated.h"

USTRUCT(BlueprintType)
struct FMissileState
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital")
    FVector Position_ECI = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital")
    FVector Velocity_ECI = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Orbital")
    FVector Acceleration_ECI = FVector::ZeroVector;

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
    void InitializeState(const FVector& InitialPositionECI, const FVector& InitialVelocityECI, double InitialMass);

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    const FMissileState& GetCurrentState() const { return CurrentState; }

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    FVector GetGravityAcceleration(const FVector& Position) const;

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    double GetAltitudeAboveEllipsoid(const FVector& PositionECI) const;

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    double GetGeocentricRadius(const FVector& PositionECI) const;

    UFUNCTION(BlueprintCallable, Category = "Orbital")
    void SetExternalAcceleration(const FVector& Accel) { ExternalAcceleration = Accel; }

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
    FVector ExternalAcceleration;

    FVector ComputeTotalAcceleration(const FVector& Position, const FVector& Velocity) const;
    FVector ComputeCentralGravity(const FVector& Position) const;
    FVector ComputeJ2Perturbation(const FVector& Position) const;
    FVector ComputeCoriolisAcceleration(const FVector& Velocity) const;
    FVector ComputeCentrifugalAcceleration(const FVector& Position) const;

    void RK4Step(double dt);
};
