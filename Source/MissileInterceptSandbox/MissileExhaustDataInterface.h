#pragma once

#include "CoreMinimal.h"
#include "Niagara/DataInterface/NiagaraDataInterfaceBase.h"
#include "MissileExhaustDataInterface.generated.h"

UCLASS()
class MISSILEINTERCEPTSANDBOX_API UMissileExhaustDataInterface : public UNiagaraDataInterface
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exhaust")
    double CurrentThrustLevel = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exhaust")
    double CurrentAtmDensity = 1.225;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exhaust")
    double CurrentAltitude = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exhaust")
    double CurrentMachNumber = 0.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exhaust")
    double ExhaustTemperature = 3000.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exhaust")
    double NozzleExitRadius = 0.5;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Exhaust")
    double ExhaustVelocityScalar = 1.0;

    UFUNCTION(BlueprintCallable, Category = "Exhaust")
    void UpdateExhaustParams(double ThrustLevel, double AtmDensity, double Altitude, double Mach);

    virtual bool InitPerInstanceData(void* PerInstanceData, FNiagaraSystemInstance* SystemInstance) override;
    virtual int32 PerInstanceDataSize() const override;
    virtual bool CopyToInternal(UNiagaraDataInterface* Destination) const override;
};
