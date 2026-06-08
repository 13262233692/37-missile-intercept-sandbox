#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PhysicsVerificationComponent.generated.h"

UCLASS(ClassGroup = (MissileSandbox), meta = (BlueprintSpawnableComponent))
class MISSILEINTERCEPTSANDBOX_API UPhysicsVerificationComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPhysicsVerificationComponent();

    UFUNCTION(BlueprintCallable, Category = "Verification")
    void RunAllVerificationTests();

    UFUNCTION(BlueprintCallable, Category = "Verification")
    bool VerifyCentralGravity();

    UFUNCTION(BlueprintCallable, Category = "Verification")
    bool VerifyJ2Perturbation();

    UFUNCTION(BlueprintCallable, Category = "Verification")
    bool VerifyRK4Integration();

    UFUNCTION(BlueprintCallable, Category = "Verification")
    bool VerifyISAModel();

    UFUNCTION(BlueprintCallable, Category = "Verification")
    bool VerifyWaveDrag();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Verification")
    int32 TestsPassed = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Verification")
    int32 TestsFailed = 0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Verification")
    FString LastTestResult;

private:
    void ReportTest(const FString& TestName, bool bPassed, const FString& Details);
};
