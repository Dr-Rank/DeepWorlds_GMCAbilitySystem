# Fork changes (branch `clear-fixes`)

This branch is **DeepWorlds' `dev` at [`e62a5b1`](https://github.com/DeepWorldsSA/DeepWorlds_GMCAbilitySystem/commit/e62a5b1)
(1 December 2026) plus four small commits**. Everything else is upstream's, unchanged.

**Engines:** built with 0 errors and 0 warnings on **UE 5.8 and UE 5.9** (Win64 Development, editor and game targets),
with GMC 2.3.9. All 445 `GMAS.*` automation tests pass on 5.8.

| Commit | Change | Why |
|---|---|---|
| `4eae39e` | Null-guard the bound queue until it is bound to GMC (`IsBoundToGMC`; `GetNextOperationID` returns 0, `MakeOperationData` and `QueueClientOperation` refuse it). | `AGMC_Pawn::PostInitializeComponents` possesses an auto-possessed AI pawn **before** GMAS binds, so a possession Blueprint that queues an ability dereferenced a null movement component and crashed the process. The ability is dropped with a warning instead. |
| `81cf652` | `MaxExp` float literal in `GMCModifierCustom_Exponent.cpp`. | C4305 truncation warning on 5.8/5.9. |
| `3dd84fd` | Depend on the `StructUtils` module only before UE 5.5; the uplugin no longer enables the deprecated plugin. | UBT warns that StructUtils is deprecated since 5.5 and will be removed; `InstancedStruct` lives in CoreUObject there. |
| `da3a2c6` | Test fixtures only: the stress, micro, replay-symmetry and set-combinatorics specs state "no clamp" explicitly. | `FAttributeClamp` defaults to an active [0, 0] clamp. Upstream fixed two specs for this; these four still failed 119 cases. |

The fork's earlier patches (`bPreventConcurrentActivation`, Client RPC on the host, payload-cache pruning, the
`StructUtils/InstancedStruct.h` include paths, and the startup prediction-clock guard) are all in upstream `dev` now,
so they are no longer carried here. The previous branch is kept as the tag `clear-fixes-archive-2026-12-15`.

**Updating:** merge or rebase a newer DeepWorlds `dev`, then check whether upstream has adopted each commit above
(search for `IsBoundToGMC`, the `f` suffix on `MaxExp`, and `StructUtils` in `GMCAbilitySystem.Build.cs`).
