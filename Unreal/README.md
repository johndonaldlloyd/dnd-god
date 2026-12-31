# Stillwater village study

UE 5.6 desktop C++ prototype. The two stops are side-by-side previews of a recurring guide. Both use the same world-local appearance record. The block buildings and guide are temporary engine primitives. The [Crossing playtest](EXPEDITION.md) adds a walking pawn and a tactical HUD with server-side commands and encounter saves. Character animation remains pending. Browser saves are unchanged.

On Windows install UE 5.6 via Epic Games Launcher and Visual Studio 2022 17.14 with Game development with C++, MSVC v143 and a Windows SDK. Right-click Stillwater.uproject and generate Visual Studio project files. Open the solution, build StillwaterEditor using Development Editor / Win64, then open the project.

The Entry map starts empty. Press Play in Selected Viewport and click inside. Use the mouse and WASD to walk down the street. Tab changes perspective and B opens the encounter. Expect four buildings, then six. Compare the two figures on your right. Both should have round heads and the same broad hat. Escape stops play. Check the Output Log for errors. This editor test is pending.

For an independent model test from Unreal/ run
```
g++ -std=c++17 Tests/Route.cpp -o route && ./route
```
This checks changes across towns, independent world copies and a different guide. It does not compile Unreal or check rendered pixels.

## Local development

No AWS account, hosted database, game server or API keys are required for this scene. After installing the Windows prerequisites above, double-click StartEditor.cmd to build and launch. For custom installs set UE_ROOT to the folder containing Engine first. Press Play after the editor opens.

On Linux with a C++17 compiler run `sh Unreal/test-local.sh` from the repository root. This runs the route and 1,000-world isolation tests in temporary storage. These are sequential in-memory tests. They do not measure concurrent player capacity, persistence or GPU performance.

## Windows compile check

Close the editor. With the prerequisites above installed, double-click BuildCheck.cmd from an extracted checkout. No generated solution is required. For automation run `Unreal\BuildCheck.cmd --no-pause` from cmd.exe at the repo root. Exit 0 requires both a successful build and the editor module DLL. The latest output replaces Saved/BuildCheck.log locally. Review paths before sharing logs.

This compiles the project editor target against an installed engine. It does not rebuild Epic's engine from source, run standalone tests, launch a viewport or validate replication. After PASS use StartEditor.cmd and follow the playtest above.
