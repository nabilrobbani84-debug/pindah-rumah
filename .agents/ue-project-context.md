# UE Project Context

*Engine: UE 5.8 · Last updated: 2026-12-25*

## Engine & Project
**Engine version:** 5.8 (`EngineAssociation`), launcher build expected. Never compiled with a real engine yet.
**Project name:** PindahRumah · **Type:** game · **Genre:** cooperative physics party game, 4–8 players
**Target platforms:** Windows (Win64)

## Modules
- `PRSimCore` (Runtime, PreDefault): engine-agnostic C++20 simulation. No UObjects, no engine headers. Also built by CMake for tests.
- `PindahRumah` (Runtime, Default): primary game module, everything under `Private/`.

## Plugins
EnhancedInput, ProceduralMeshComponent. Editor-only and optional: ModelContextProtocol, AllToolsets.

## Conventions
- Prefix `PR`; Epic type prefixes; `TObjectPtr` for `UPROPERTY` references.
- Comments and log text in Indonesian, identifiers in English.
- SI units in `PRSimCore`, centimetres in Unreal; convert only through `PRCommon.h`.
- No hand-made binary assets: input, UI and geometry are created in code. Maps: `/Engine/Maps/Entry`.

## Gameplay Framework
`APRGameMode`, `APRGameState`, `APRPlayerController`, `APRPlayerState`, `APRCharacter`, `UPRGameInstance`, `UPRGameUserSettings`, `APRCameraManager`. `UPRMatchComponent` owns `PRSim::MatchSim` on the server.

## Networking
Listen server, direct IP, IpNetDriver. Classic replication. One custom-serialised snapshot on GameState at 20 Hz; clients interpolate 100 ms behind. No ReplicationGraph, no Iris-specific code. Max 8 players.

## Input · UI · Saves
Enhanced Input built in code (`PRInputConfig`). Slate HUD and menus, no UMG. Progress and options live in `UPRGameUserSettings`.

## Not used
GAS, World Partition, StateTree, Behavior Trees, Mass, Niagara assets.

## Build
Targets: Game, Editor, Server. Scripts in `Tools/*.ps1`. Source control: Git with LFS attributes for binary assets.
