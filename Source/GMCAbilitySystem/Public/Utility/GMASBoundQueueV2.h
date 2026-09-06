#pragma once

#include "StructUtils/InstancedStruct.h"
#include "GMASBoundQueueV2_Operations.h"
#include "GMCAbilitySystem.h"          // LogGMCAbilitySystem, used by the BindToGMC guard below
#include "GMCMovementUtilityComponent.h"
#include "GMASBoundQueueV2.generated.h"

class UGMC_MovementUtilityCmp;
class UGMCMovementComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnServerOperationAdded, int, OperationID, FInstancedStruct, OperationData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnServerOperationForced, FInstancedStruct, OperationData);


USTRUCT()
struct  FGMASBoundQueueV2
{
	GENERATED_BODY()
	// Events
	FOnServerOperationAdded OnServerOperationAdded;
	FOnServerOperationForced OnServerOperationForced;

	UPROPERTY()
	UGMC_MovementUtilityCmp* GMCMovementComponent = nullptr;

	// Incremented each ancillary tick, on the server and on the client. Used to expire stale operation data.
	int64 GMCMoveCounter = 0;

	// OperationID -> GMCMoveCounter when its payload was cached. Every payload removal goes through
	// RemovePayloadByID, so an entry never outlives its payload. A re-cache refreshes the entry.
	TMap<int32, int64> OperationDataCacheExpiration;

	void ClearStaleOperationData();
	
	int NextOperationID = 0;
	
	/**
	 * True once BindToGMC() has run. Until then every operation-queuing path on this struct is
	 * unusable, because they all need GMCMovementComponent.
	 */
	bool IsBoundToGMC() const { return GMCMovementComponent != nullptr; }

	// Get the next operation ID
	// Any positive ID is a server generated operation
	// Any negative ID is a client generated operation
	// Returns 0 when this queue is not yet bound to GMC. 0 is never a valid ID (the counter starts
	// at 0 and is pre-incremented or pre-decremented), so callers use it as the failure sentinel.
	int GetNextOperationID()
	{
		// CLEAR patch: this used to dereference GMCMovementComponent unguarded, and the member
		// defaults to nullptr until BindToGMC() runs. QueueAbility() is BlueprintCallable, so any
		// Blueprint that activates an ability before binding took down the whole process with
		// EXCEPTION_ACCESS_VIOLATION reading 0x d8 (the Owner pointer inside GetNetMode()).
		//
		// That is reachable in normal use, not just by misuse. AGMC_Pawn::PostInitializeComponents
		// calls Super::PostInitializeComponents() -- which spawns and possesses the default AI
		// controller when AutoPossessAI is set, running possession Blueprints -- BEFORE it calls
		// SetupReplicationComponent(), which is what eventually reaches BindToGMC(). So an
		// auto-possessed AI pawn whose possession logic queues an ability crashes on load, while a
		// player pawn does not, because player possession happens later. See the GMC ordering note
		// in docs/AI/IMPLEMENTATION_STATUS.md.
		//
		// Guarded here rather than in QueueAbility() because every MakeOperationData() caller
		// (abilities, effects, impulses, SetActorLocation, client-auth paths) reaches this same
		// line -- roughly ten separate doors into one null dereference.
		if (!IsBoundToGMC())
		{
			UE_LOG(LogGMCAbilitySystem, Warning,
				TEXT("GMASBoundQueueV2: operation requested before BindToGMC(); dropping it. "
					 "An ability or effect was queued before the ability component finished binding "
					 "to its GMC movement component -- commonly an auto-possessed AI pawn whose "
					 "possession Blueprint activates an ability."));
			return 0;
		}

		if (GMCMovementComponent->GetNetMode() != NM_Client)
		{
			return ++NextOperationID;
		}
		return --NextOperationID;
	}

	// OperationID, OperationPayload
protected:
	TMap<int, FInstancedStruct> OperationPayloads;

public:
	// Accessors for OperationPayloads
	
	void RemovePayloadByID(const int OperationID)
	{
		OperationPayloads.Remove(OperationID);
		OperationDataCacheExpiration.Remove(OperationID);
	}

	// Make a GetOperationByID
	FInstancedStruct GetPayloadByID(const int OperationID)
	{
		if (OperationPayloads.Contains(OperationID))
		{
			return OperationPayloads[OperationID];
		}
		return FInstancedStruct();
	}

	bool HasPayloadByID(const int OperationID) const
	{
		return OperationPayloads.Contains(OperationID);
	}

	int GetPayloadCount() const
	{
		return OperationPayloads.Num();
	}

	
	TArray<int> OperationQueue;
	
	// GMC
	void BindToGMC(UGMC_MovementUtilityCmp* MovementComponent);
	void GenPreLocalMoveExecution();
	void GenAncillaryTick(float DeltaTime);
	
	//// GMC Bound
	//
	// Operation Data used to actually process the operation
	// These are only ever sent via RPC from the server to the client then cached
	// GMC moves will access the caches instead of storing it all in moves
	int BI_OperationData;
	FInstancedStruct OperationData;
	//// End GMC Bound

	void CacheOperationPayload(const int OperationID, const FInstancedStruct& Payload);
	
	// Wrappers for building instanced structs for each data type
	// Adds the Operation ID to the data and stores the payload in OperationPayloads
	template <typename T>
	int MakeOperationData(const T& Data)
	{
		static_assert(TIsDerivedFrom<T, FGMASBoundQueueV2OperationBaseData>::IsDerived, "T must be derived from FGMASBoundQueueV2BaseData");

		T BuiltData = Data;
		BuiltData.OperationID = GetNextOperationID();

		// 0 means the queue is not bound to GMC yet (GetNextOperationID already warned). Do not
		// cache a payload under an invalid ID -- that would leak an entry no drain path can match.
		if (BuiltData.OperationID == 0)
		{
			return 0;
		}

		FInstancedStruct OutStruct;
		OutStruct.InitializeAs<T>(BuiltData);

		// Add to payload cache to reference it later
		CacheOperationPayload(BuiltData.OperationID, OutStruct);

		return BuiltData.OperationID;
	}

	// Operation types that the client can supply for the server to run
	// Treat these as unsafe client-supplied data
	TArray<UScriptStruct*> ValidClientInputOperationTypes = {
		FGMASBoundQueueV2AbilityActivationOperation::StaticStruct(),
		FGMASBoundQueueV2AcknowledgeOperation::StaticStruct(),
		FGMASBoundQueueV2BatchAcknowledgeOperation::StaticStruct(),
		FGMASBoundQueueV2ClientAuthAbilityActivationOperation::StaticStruct(),
		FGMASBoundQueueV2ClientAuthEffectOperation::StaticStruct(),
		FGMASBoundQueueV2ClientAuthRemoveEffectOperation::StaticStruct()
	};

	bool IsValidGMASOperation(const FInstancedStruct& Data) const;
	
	bool IsValidClientOperation(const FInstancedStruct& Data) const;

	// Queue a Client operation
	void QueueClientOperation(const int OperationID);

	// Queue a ServerAuth operation
	void QueueServerOperation(const int OperationID, const float Timeout = 1.0f);
	
	bool CurrentOperationIsOfType(const UScriptStruct* T) const
	{
		return OperationData.GetScriptStruct() == T;
	}

	// Process a server operation that the client has sent an ack for
	void ServerAcknowledgeOperation(int ID);
	
	// Operations (referenced by ID to OperationPayloads) that the Client has queued
	// Key: Operation Id
	TArray<int> ClientQueuedOperations;

	// Operations that the server has sent to the client but haven't been acknowledged yet
	// If the client doesn't acknowledge the operation in time, the server will force it
	// Map: OperationId -> GracePeriod
	TMap<int, float> ServerQueuedBoundOperationsGracePeriods;

	// Transient flag set during batch dispatch in ProcessOperation. Suppresses
	// per-sub-op AckOp writes to OperationData (which is a single bound slot
	// that would race for the slot if N sub-ops each wrote their own ack).
	// The final FGMASBoundQueueV2BatchAcknowledgeOperation is written once at
	// the end of the batch, carrying every successfully-processed sub-op ID.
	bool bInBatchDispatch = false;

	// Runs checks on the current state of the queue and logs any issues found
	void CheckValidState() const;
};

// Operations
#pragma region Operations

#pragma endregion Operations
