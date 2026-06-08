#include "MissileExhaustDataInterface.h"
#include "MissileInterceptSandbox.h"

void UMissileExhaustDataInterface::UpdateExhaustParams(double ThrustLevel, double AtmDensity, double Altitude, double Mach)
{
    CurrentThrustLevel = ThrustLevel;
    CurrentAtmDensity = AtmDensity;
    CurrentAltitude = Altitude;
    CurrentMachNumber = Mach;

    ExhaustTemperature = 3000.0 * FMath::Max(ThrustLevel, 0.1);

    ExhaustVelocityScalar = 1.0 + 2.0 * FMath::Max(ThrustLevel, 0.0);

    if (Altitude > 50000.0)
    {
        double VacuumFactor = FMath::Min((Altitude - 50000.0) / 30000.0, 1.0);
        ExhaustVelocityScalar *= (1.0 + 0.3 * VacuumFactor);
    }
}

bool UMissileExhaustDataInterface::InitPerInstanceData(void* PerInstanceData, FNiagaraSystemInstance* SystemInstance)
{
    return true;
}

int32 UMissileExhaustDataInterface::PerInstanceDataSize() const
{
    return 0;
}

bool UMissileExhaustDataInterface::CopyToInternal(UNiagaraDataInterface* Destination) const
{
    if (!Super::CopyToInternal(Destination)) return false;

    UMissileExhaustDataInterface* Other = Cast<UMissileExhaustDataInterface>(Destination);
    if (!Other) return false;

    Other->CurrentThrustLevel = CurrentThrustLevel;
    Other->CurrentAtmDensity = CurrentAtmDensity;
    Other->CurrentAltitude = CurrentAltitude;
    Other->CurrentMachNumber = CurrentMachNumber;
    Other->ExhaustTemperature = ExhaustTemperature;
    Other->NozzleExitRadius = NozzleExitRadius;
    Other->ExhaustVelocityScalar = ExhaustVelocityScalar;

    return true;
}
