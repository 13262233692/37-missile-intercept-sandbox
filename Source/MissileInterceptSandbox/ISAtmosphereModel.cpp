#include "ISAtmosphereModel.h"
#include "MissileInterceptSandbox.h"

UISAtmosphereModel::UISAtmosphereModel()
{
    PrimaryComponentTick.bCanEverTick = false;
    InitializeLayers();
}

void UISAtmosphereModel::BeginPlay()
{
    Super::BeginPlay();
    InitializeLayers();
}

void UISAtmosphereModel::InitializeLayers()
{
    Layers[0] = { 0.0,     288.15,  101325.0,    -0.0065,  false };
    Layers[1] = { 11000.0, 216.65,  22632.1,      0.0,     true  };
    Layers[2] = { 20000.0, 216.65,  5474.89,      0.001,   false };
    Layers[3] = { 32000.0, 228.65,  868.019,      0.0028,  false };
    Layers[4] = { 47000.0, 270.65,  110.906,      0.0,     true  };
    Layers[5] = { 51000.0, 270.65,  66.9389,     -0.0028,  false };
    Layers[6] = { 71000.0, 214.65,  3.95642,     -0.002,   false };
}

int32 UISAtmosphereModel::FindLayerIndex(double AltitudeMeters) const
{
    if (AltitudeMeters < 0.0) return 0;

    for (int32 i = NumLayers - 1; i >= 0; --i)
    {
        if (AltitudeMeters >= Layers[i].BaseAltitude)
        {
            return i;
        }
    }
    return 0;
}

double UISAtmosphereModel::GetTemperature(double AltitudeMeters) const
{
    if (AltitudeMeters < 0.0) AltitudeMeters = 0.0;
    if (AltitudeMeters > 86000.0) return 186.87;

    int32 LayerIdx = FindLayerIndex(AltitudeMeters);
    const FLayerParams& Layer = Layers[LayerIdx];
    double dh = AltitudeMeters - Layer.BaseAltitude;

    if (Layer.bIsIsothermal)
    {
        return Layer.BaseTemperature;
    }

    return Layer.BaseTemperature + Layer.LapseRate * dh;
}

double UISAtmosphereModel::GetPressure(double AltitudeMeters) const
{
    if (AltitudeMeters < 0.0) return SeaLevelPressure;
    if (AltitudeMeters > 86000.0) return 0.0;

    int32 LayerIdx = FindLayerIndex(AltitudeMeters);
    const FLayerParams& Layer = Layers[LayerIdx];
    double dh = AltitudeMeters - Layer.BaseAltitude;

    if (Layer.bIsIsothermal)
    {
        double Exponent = -EarthGravityISA * MolarMassAir * dh / (UniversalGasConstant * Layer.BaseTemperature);
        return Layer.BasePressure * FMath::Exp(Exponent);
    }

    double T = GetTemperature(AltitudeMeters);
    double Exponent = -EarthGravityISA * MolarMassAir / (UniversalGasConstant * Layer.LapseRate);
    return Layer.BasePressure * FMath::Pow(T / Layer.BaseTemperature, Exponent);
}

double UISAtmosphereModel::GetDensity(double AltitudeMeters) const
{
    double T = GetTemperature(AltitudeMeters);
    double P = GetPressure(AltitudeMeters);

    if (T < 1.0) return 0.0;

    return P / (SpecificGasConstant * T);
}

double UISAtmosphereModel::GetSpeedOfSound(double AltitudeMeters) const
{
    double T = GetTemperature(AltitudeMeters);
    if (T < 1.0) return 0.0;

    return FMath::Sqrt(GammaAir * SpecificGasConstant * T);
}

double UISAtmosphereModel::GetDynamicViscosity(double Temperature) const
{
    if (Temperature < 1.0) return 0.0;

    double T32 = FMath::Pow(Temperature, 1.5);
    return SutherlandC1 * T32 / (Temperature + SutherlandS);
}

double UISAtmosphereModel::ComputeMachNumber(double VelocityMagnitude, double AltitudeMeters) const
{
    double A = GetSpeedOfSound(AltitudeMeters);
    if (A < 1.0) return 0.0;

    return VelocityMagnitude / A;
}

FISAAtmosphereData UISAtmosphereModel::GetAtmosphereAtAltitude(double AltitudeMeters) const
{
    FISAAtmosphereData Data;

    Data.Temperature = GetTemperature(AltitudeMeters);
    Data.Pressure = GetPressure(AltitudeMeters);
    Data.Density = GetDensity(AltitudeMeters);
    Data.SpeedOfSound = GetSpeedOfSound(AltitudeMeters);
    Data.DynamicViscosity = GetDynamicViscosity(Data.Temperature);

    if (Data.Density > 0.0)
    {
        Data.KinematicViscosity = Data.DynamicViscosity / Data.Density;
    }

    Data.ThermalConductivity = 0.0253 * FMath::Pow(Data.Temperature / 288.15, 0.75);

    return Data;
}
