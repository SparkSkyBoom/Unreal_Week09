// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "UserPlayerState.generated.h"


UENUM(BlueprintType)
enum class EPlayerRoomState : uint8
{
	NotReady,
	Ready,
	Playing
};

/**
 * 
 */
UCLASS()
class NUMBERBASEBALL_API AUserPlayerState : public APlayerState
{
	GENERATED_BODY()
	
public:
	AUserPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void OnRep_PlayerName() override;
	
	void InitializePlayerGameStart();
	
	
	
	UPROPERTY(ReplicatedUsing = OnRep_IsReady, BlueprintReadOnly, Category = "Lobby")
	bool bIsReady;
	
	UFUNCTION()
	void OnRep_IsReady();
	
	
	UPROPERTY(ReplicatedUsing = OnRep_CurrentLife)
	int32 CurrentLife;

	UFUNCTION()
	void OnRep_CurrentLife();

	int32 GetCurrentTryCount() const;
	int32 GetMaxTryCount() const;

	static const int32 MaxTryCount = 3;
};
