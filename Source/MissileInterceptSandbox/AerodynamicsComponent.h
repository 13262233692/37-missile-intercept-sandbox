#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ISAtmosphereModel.h"
#include "AerodynamicsComponent.generated.h"

USTRUCT(BlueprintType)
struct FAeroForces
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    FVector3d DragForce_Body = FVector3d::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    FVector3d LiftForce_Body = FVector3d::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    FVector3d SideForce_Body = FVector3d::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    FVector3d TotalForce_Body = FVector3d::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    FVector3d TotalForce_World = FVector3d::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    double DragCoefficient = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    double LiftCoefficient = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    double DynamicPressure = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    double MachNumber = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    double ReynoldsNumber = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    double AngleOfAttack = 0.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    double SideslipAngle = 0.0;
};

USTRUCT(BlueprintType)
struct FMomentForces
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    FVector3d PitchMoment_Body = FVector3d::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    FVector3d YawMoment_Body = FVector3d::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    FVector3d RollMoment_Body = FVector3d::ZeroVector;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics")
    FVector3d TotalMoment_Body = FVector3d::ZeroVector;
};

UCLASS(ClassGroup = (MissileSandbox), meta = (BlueprintSpawnableComponent))
class MISSILEINTERCEPTSANDBOX_API UAerodynamicsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UAerodynamicsComponent();

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    UFUNCTION(BlueprintCallable, Category = "Aerodynamics")
    void Initialize(UISAtmosphereModel* AtmosphereModel);

    UFUNCTION(BlueprintCallable, Category = "Aerodynamics")
    FAeroForces ComputeAerodynamicForces(
        const FVector3d& Velocity_World,
        const FQuat4d& Orientation,
        double AltitudeMeters
    );

    UFUNCTION(BlueprintCallable, Category = "Aerodynamics")
    FMomentForces ComputeAerodynamicMoments(
        const FVector3d& AngularVelocity_Body,
        const FAeroForces& AeroForces
    );

    UFUNCTION(BlueprintCallable, Category = "Aerodynamics")
    double ComputeWaveDragCoefficient(double Mach, double AltitudeMeters) const;

    UFUNCTION(BlueprintCallable, Category = "Aerodynamics")
    double ComputeSkinFrictionDrag(double Mach, double ReynoldsNumber) const;

    UFUNCTION(BlueprintCallable, Category = "Aerodynamics")
    double ComputeLiftCoefficient(double Mach, double Alpha) const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Geometry")
    double ReferenceArea = 1.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Geometry")
    double ReferenceLength = 10.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Geometry")
    double ReferenceSpan = 1.5;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Geometry")
    double FinenessRatio = 15.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Geometry")
    double NoseConeHalfAngle = 10.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Stability")
    double CmAlpha = -2.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Stability")
    double CnBeta = 1.5;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Stability")
    double ClRollDamping = -0.1;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Stability")
    double Cmq = -15.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Stability")
    double Cnr = -2.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aerodynamics|Stability")
    double Clp = -1.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics|Debug")
    FAeroForces LastAeroForces;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics|Debug")
    FMomentForces LastMoments;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aerodynamics|Debug")
    FISAAtmosphereData CurrentAtmosphere;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    UISAtmosphereModel* AtmosphereModel = nullptr;

    void ComputeAngleOfAttackAndSideslip(
        const FVector3d& Velocity_Body,
        double& OutAlpha,
        double& OutBeta
    ) const;

    FVector3d TransformBodyToWorld(const FVector3d& BodyVec, const FQuat4d& Orientation) const;
};
