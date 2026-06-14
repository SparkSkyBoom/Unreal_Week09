// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "MultiGameStateBase.generated.h"

/**
 * 
 */

UENUM(BlueprintType)
enum class EMatchState : uint8
{
	Lobby,
	InGame,
	GameResult
};

UENUM(BlueprintType)
enum class ETurnState : uint8
{
	ReadyToStart,
	RoundStart,
	PlayerTurn,
	Judging,
	RoundEnd
};

UCLASS()
class NUMBERBASEBALL_API AMultiGameStateBase : public AGameStateBase
{
	GENERATED_BODY()
	AMultiGameStateBase(const FObjectInitializer& ObjectInitializer);
	
public:
	UFUNCTION(NetMulticast, Reliable)
	void NotifyAllMessage(const FString& Message);

	UFUNCTION(NetMulticast, Reliable)
	void NotifyAllChat(const FString& SenderName, const FString& Message);
	int32 PlayerMaxCount;

	// GameLoop 관련
	
	UPROPERTY(Replicated)
	EMatchState MatchState;
	
	UPROPERTY(Replicated)
	ETurnState TurnState;
	
	void InitializeLobby();

	void InitializeGameStart();
	
	void InitializeRoundStart();
	
	bool CheckAllPlayersReady();
	
	void SetTurnStatePlayTurn();
	
	
	
	void SetTurnStateJudgeTurn();

	void JudgeGuess(const FString& GuessString, int32& OutStrikes, int32& OutBalls) const;

	// CurrentPlayerIndex를 증가시키고, 모든 플레이어 순서가 끝났으면 true 반환
	bool AdvancePlayerIndex();

	bool CheckAllPlayersEliminated() const;

	APlayerState* GetCurrentPlayerState();

protected:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
private:
	int32 CurrentRound;
	int CurrentPlayerIndex;
	
	int32 GoalNumber;
	int32 GoalNumberCheckArray[10];
	
};
