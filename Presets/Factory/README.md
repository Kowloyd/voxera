Factory presets (500) are generated deterministically in `Source/Presets/FactoryPresets.cpp`, so installs and
updates can never overwrite or corrupt them. Run `VoxeraExportFactory <dir>` to write them out as `.voxpreset` JSON.
User presets live in `<app data>/VOXERA/User Presets` (never touched by installers).
