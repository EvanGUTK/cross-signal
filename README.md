# Cross Signal

Cross Signal is a first-person Unreal Engine arena shooter where aim lock and enemy detection are abilities everybody gets. Fight bot waves, earn credits, and spend them between runs on aim lock, ESP, or rifle upgrades.

## Play locally

Use Unreal Engine 5.9 for Windows with the installed template resources, a C++ toolchain supported by Unreal, and PowerShell. Clone the repo and run these commands from its root. Replace the example engine path with your installation.

```powershell
$engine = 'C:\Program Files\Epic Games\UE_5.9'
.\scripts\Install-TemplateAssets.ps1 -EngineRoot $engine
$project = (Resolve-Path .\CrossSignal.uproject).Path
& "$engine\Engine\Build\BatchFiles\Build.bat" CrossSignalEditor Win64 Development "-Project=$project" -WaitMutex
& "$engine\Engine\Binaries\Win64\UnrealEditor.exe" $project -game
```

The project opens at the customization screen. Mouse or keyboard works there. Press **Enter** or click **Deploy** to start a run.

- **WASD** moves, **Shift** sprints, **Ctrl** crouches, **Space** jumps, and **Alt** dodges.
- Hold **right mouse** to acquire a clear target and **left mouse** to fire. Move the mouse to override the lock. **Q** cycles unlocked aim points and **R** reloads.
- Back in the loadout, use **1** for aim lock, **2** for ESP, and **3** for rifle upgrades. A credit comes every two kills. Chest is available at the start, then torso, arm, and head unlock as you level aim lock.
- Three kills earn one faster reload. Five extend ESP range for eight seconds. The loadout and credits save locally.

## Optional Fab scenery

Open the project in the Unreal Editor and import the free [Sci-Fi Modular Outpost pack](https://www.fab.com/listings/91fba78b-82b7-4096-a537-74d322171c40) through Fab so it appears under `/Game/TheSettlement`. The arena is playable with its base geometry before the import.

## Verification

After building, use the native smoke test to check cover, progression, targeting, mouse override, and bot damage.

```powershell
& "$engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -game -CrossSignalSmoke -nullrhi -unattended -nosound
```

## License

The original source code and documentation are [MIT licensed](LICENSE). The setup script copies Unreal template assets from your engine installation. Unreal Engine and Fab assets are available under their respective terms. [Unreal Engine EULA](https://www.unrealengine.com/eula/unreal) ? [Fab Standard License](https://www.fab.com/eula)
