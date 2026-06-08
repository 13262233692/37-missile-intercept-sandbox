#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ISAtmosphereModel.generated.h"

USTRUCT(BlueprintType)
struct FISAAtmosphereData
{
    GENERATED_BODY()

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
    double Temperature = 288.15;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
    double Pressure = 101325.0;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
    double Density = 1.225;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
    double SpeedOfSound = 340.3;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
    double DynamicViscosity = 1.789e-5;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
    double KinematicViscosity = 1.461e-5;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Atmosphere")
    double ThermalConductivity = 0.0253;
};

UCLASS(ClassGroup = (MissileSandbox), meta = (BlueprintSpawnableComponent))
class MISSILEINTERCEPTSANDBOX_API UISAtmosphereModel : public UActorComponent
{
    GENERATED_BODY()

public:
    UISAtmosphereModel();

    UFUNCTION(BlueprintCallable, Category = "Atmosphere")
    FISAAtmosphereData GetAtmosphereAtAltitude(double AltitudeMeters) const;

    UFUNCTION(BlueprintCallable, Category = "Atmosphere")
    double GetTemperature(double AltitudeMeters) const;

    UFUNCTION(BlueprintCallable, Category = "Atmosphere")
    double GetPressure(double AltitudeMeters) const;

    UFUNCTION(BlueprintCallable, Category = "Atmosphere")
    double GetDensity(double AltitudeMeters) const;

    UFUNCTION(BlueprintCallable, Category = "Atmosphere")
    double GetSpeedOfSound(double AltitudeMeters) const;

    UFUNCTION(BlueprintCallable, Category = "Atmosphere")
    double GetDynamicViscosity(double Temperature) const;

    UFUNCTION(BlueprintCallable, Category = "Atmosphere")
    double ComputeMachNumber(double VelocityMagnitude, double AltitudeMeters) const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double SeaLevelTemperature = 288.15;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double SeaLevelPressure = 101325.0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double SeaLevelDensity = 1.225;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double MolarMassAir = 0.0289644;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double UniversalGasConstant = 8.31447;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double SpecificGasConstant = 287.058;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double GammaAir = 1.4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double SutherlandC1 = 1.458e-6;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double SutherlandS = 110.4;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Atmosphere|Constants")
    double EarthGravityISA = 9.80665;

protected:
    virtual void BeginPlay() override;

private:
    struct FLayerParams
    {
        double BaseAltitude;
        double BaseTemperature;
        double BasePressure;
        double LapseRate;
        bool bIsIsothermal;
    };

    static constexpr int32 NumLayers = 7;
    FLayerParams Layers[NumLayers];

    void InitializeLayers();
    int32 FindLayerIndex(double AltitudeMeters) const;
};
