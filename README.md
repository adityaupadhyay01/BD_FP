# BD: Final Protocol

A 20–25 minute narrative bomb-disposal thriller, built in Unreal Engine 5.8 (C++ + Blueprints).

## Status
Greybox phase. The first playable prototype is the final defusal bomb (`Source/BD_Final_Protocol/Bomb/`).

## Requirements
- Unreal Engine 5.8.4
- Visual Studio 2026 Community (Game development with C++, Desktop development with C++, .NET desktop development)
- Git + Git LFS

## Getting started
```powershell
git lfs install
git clone https://github.com/adityaupadhyay01/BD_FP.git C:\UE\BD_Final_Protocol
```
Right-click `BD_Final_Protocol.uproject` → **Generate Visual Studio project files**, then open the `.uproject` and let it rebuild modules.

Keep the project on a path without spaces and outside OneDrive.

## Layout
| Path | What |
|---|---|
| `Source/BD_Final_Protocol/Bomb/` | Bomb actor and bomb parts (wires, tape, receiver) |
| `Source/BD_Final_Protocol/` | Player character, controller, game mode (from the First Person template) |
| `Content/` | Maps and assets (stored with Git LFS) |
| `Config/` | Project settings |

## License / Usage
Copyright (c) 2026 Aditya Upadhyay and the BD: Final Protocol team. All rights reserved.

This repository is for team members only. No one outside the team has permission to use, copy, modify, distribute, or publish any part of this code, its assets, or the game design, in whole or in part, without written permission from the project owner.

Unreal Engine template code and content included here belong to Epic Games and are used under the Unreal Engine EULA.
