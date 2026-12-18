<p align="center">
  <a href="" rel="noopener">
 <img width=200px height=200px src="https://i.imgur.com/WlQIK41.png" alt="Project logo"></a>
</p>

<h3 align="center">GMC Ability System (GMAS): <code>clear-fixes</code> fork</h3>

<div align="center">

  [![License](https://img.shields.io/badge/license-MIT-blue.svg)](/LICENSE)
  ![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8%20%7C%205.9-informational)
  ![GMC](https://img.shields.io/badge/GMC-2.3.9%20%7C%202.3.10-informational)

</div>

---

GMAS is an ability system for the
[General Movement Component](https://www.unrealengine.com/marketplace/en-US/product/general-movement-component) (GMC),
written by [Reznok](https://github.com/reznok/GMCAbilitySystem). Its documentation is on the
[upstream Wiki](https://github.com/reznok/GMCAbilitySystem/wiki).

This branch, `clear-fixes`, is **[DeepWorlds' `dev`](https://github.com/DeepWorldsSA/DeepWorlds_GMCAbilitySystem/tree/dev)
plus a few small commits**. It supports **Unreal Engine 5.9** and 5.8 and builds against released GMC. It is the GMAS
used by CLEAR and by Traverse Anywhere's GMC setup.

```
reznok/GMCAbilitySystem  ->  DeepWorldsSA/DeepWorlds_GMCAbilitySystem (dev)  ->  Dr-Rank/DeepWorlds_GMCAbilitySystem (clear-fixes)
```

## Base

DeepWorlds `dev` at [`64dc631`](https://github.com/DeepWorldsSA/DeepWorlds_GMCAbilitySystem/commit/64dc631)
(17 December 2026), merged in `ddd9cce`. Everything not listed below is upstream's code, unchanged.

## Engine and GMC support

| | Status |
|---|---|
| **UE 5.9** | Supported. Builds with 0 errors and 0 GMAS warnings (Win64 Development, editor and game targets). |
| **UE 5.8** | Supported. Built with 0 errors and 0 warnings at the previous base (`e62a5b1`); the two commits since change no engine-specific code. |
| UE 5.5 – 5.7 | Not tested. The `StructUtils` switch below is written for them, but nothing else has been checked. |
| UE 5.4 and older | Not tested. They still get the `StructUtils` dependency. |
| **GMC 2.3.10** | Supported. Built on UE 5.9 (source build 5.9.0), and all 447 `GMAS.*` automation tests pass (18 December 2026). |
| **GMC 2.3.9** | Supported. Built and tested on UE 5.8 and 5.9 at the previous base. |

**What 5.9 support involved.** Upstream `dev` builds on 5.9 but with warnings that the fork fixes:

- **C4305 truncation:** `MaxExp` in `GMCModifierCustom_Exponent.cpp` was a double literal assigned to a float.
- **StructUtils deprecation:** the uplugin enabled the deprecated `StructUtils` plugin, and `Build.cs` depended on its
  module unconditionally. `InstancedStruct` has lived in CoreUObject since UE 5.5.
- **Validation tolerance:** upstream's newest commit calls a GMC function that released GMC does not have, so `dev`
  does not compile against GMC 2.3.9 or 2.3.10 at all. See the last row of the table below.

## Differences from DeepWorlds `dev`

| Commit | Change | Why |
|---|---|---|
| `4eae39e` | The bound queue refuses work until it is bound to GMC: `IsBoundToGMC`; `GetNextOperationID` returns 0; `MakeOperationData` and `QueueClientOperation` refuse with a warning. | `AGMC_Pawn::PostInitializeComponents` possesses an auto-possessed AI pawn **before** GMAS binds. A possession Blueprint that queued an ability dereferenced a null movement component and crashed the process. |
| `81cf652` | `MaxExp` uses a float literal. | C4305 warning on UE 5.8 and 5.9. |
| `3dd84fd` | Depends on the `StructUtils` module only before UE 5.5; the uplugin no longer enables the plugin. | UBT warns that StructUtils is deprecated since 5.5 and will be removed. |
| `da3a2c6` | Test fixtures only: the stress, micro, replay-symmetry and set-combinatorics specs state "no clamp" explicitly. | `FAttributeClamp` defaults to an active [0, 0] clamp. Upstream fixed two specs for this; these four still failed 119 cases. |
| `0d3314a` | `GMAS_WITH_GMC_VALIDATION_TOLERANCE` (in `GMCAbilitySystem.Build.cs`, default **0**) gates the two `SetSinglePrecisionFloatValidationTolerance` calls from upstream `64dc631`. At 0, an attribute with a non-zero `ValueValidationTolerance` logs a warning and validates at GMC's default tolerance. | Upstream builds against a GMC with that function; GMC 2.3.9 and 2.3.10 do not have it. The data field and the `BL.GMAS.TraceAttrTick` trace are kept. Set the define to 1 only with a GMC that provides the function. |

Docs-only commits (this README, `Docs/FORK_CHANGES.md`) are not listed.

**No longer carried**, because upstream `dev` has them now: `bPreventConcurrentActivation`, Client RPC on the host,
payload-cache pruning, the `StructUtils/InstancedStruct.h` include paths and the startup prediction-clock guard. The
fork's branch from before 15 December 2026 is kept as the tag `clear-fixes-archive-2026-12-15`.

## Install

1. Install GMC 2.3.9 or 2.3.10 (as an engine or project plugin).
2. Clone this branch into your project's `Plugins` folder:

   ```
   git clone -b clear-fixes https://github.com/Dr-Rank/DeepWorlds_GMCAbilitySystem.git Plugins/GMCAbilitySystem
   ```
3. Regenerate project files and build.

## Updating from upstream

1. Merge DeepWorlds `dev` into `clear-fixes`.
2. For each commit in the table above, check whether upstream has adopted it, and drop it if so:
   - search for `IsBoundToGMC`;
   - check the `f` suffix on `MaxExp`;
   - check `StructUtils` in `GMCAbilitySystem.Build.cs`;
   - search GMC for `SetSinglePrecisionFloatValidationTolerance`; once a released GMC has it, remove the define.
3. Build on 5.8 and 5.9 and run the `GMAS.*` automation tests.
4. Update this README.

## Licence

MIT, as upstream. See [LICENSE](LICENSE).
