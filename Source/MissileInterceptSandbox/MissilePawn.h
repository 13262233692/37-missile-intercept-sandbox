#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "OrbitalMechanicsComponent.h"
#include "AerodynamicsComponent.h"
#include "ISAtmosphereModel.h"
#include "NiagaraComponent.h"
#include "MissilePawn.generated.h"

UCLASS()
class MISSILEINTERCEPTSANDBOX_API AMissilePawn : public APawn
{
    GENERATED_BODY()

public:
    AMissilePawn();

    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    UFUNCTION(BlueprintCallable, Category = "Missile")
    void LaunchMissile(
        const FVector& LaunchPositionECI,
        const FVector& LaunchVelocityECI,
        double InitialMass,
        double ThrustForce,
        double BurnDuration,
        double SpecificImpulse
    );

    UFUNCTION(BlueprintCallable, Category = "Missile")
    FVector GetWorldPositionFromECI() const;

    UFUNCTION(BlueprintCallable, Category = "Missile")
    FQuat GetWorldOrientationFromECI() const;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|Components")
    UOrbitalMechanicsComponent* OrbitalMechanics;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|Components")
    UAerodynamicsComponent* Aerodynamics;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|Components")
    UISAtmosphereModel* AtmosphereModel;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|Components")
    UNiagaraComponent* ExhaustEffect;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Propulsion")
    double ThrustForce = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Propulsion")
    double BurnDuration = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Propulsion")
    double SpecificImpulse = 300.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Propulsion")
    double ExhaustVelocity = 2943.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Propulsion")
    FVector ThrustDirection_Body = FVector(1.0, 0.0, 0.0);

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    bool bIsLaunched = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    bool bIsThrusting = false;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    double MissionTime = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    double CurrentMass = 30000.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    double MassFlowRate = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    double Altitude = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    double Speed = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    double MachNumber = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    FAeroForces CurrentAeroForces;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Missile|State")
    FMomentForces CurrentMoments;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|WorldMapping")
    double ECIToWorldScale = 0.01;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|WorldMapping")
    FVector ECIOffset = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Debug")
    bool bDrawTrajectory = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Debug")
    float TrajectoryDrawDuration = 300.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missile|Debug")
    FColor TrajectoryColor = FColor::Red;

protected:
    virtual void BeginPlay() override;

private:
    FVector AngularVelocity_Body;
    FVector PreviousVelocity_ECI;

    void UpdatePropulsion(double DeltaTime);
    void UpdatePhysicsCoupling(double DeltaTime);
    void UpdateVisuals();
    void UpdateExhaustEffect();
    void DrawDebugTrajectory();
};
