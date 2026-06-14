// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/MultiGameStateBase.h"

#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Player/UserPlayerController.h"
#include "Player/UserPlayerState.h"

void AMultiGameStateBase::NotifyAllChat_Implementation(const FString& SenderName, const FString& Message)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (IsValid(PC) && PC->IsLocalController())
	{
		AUserPlayerController* PlayerController = Cast<AUserPlayerController>(PC);
		if (IsValid(PlayerController))
		{
			PlayerController->ReceiveChatMessage(SenderName, Message);
		}
	}
}

void AMultiGameStateBase::NotifyAllMessage_Implementation(const FString& Message)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	
	if (IsValid(PC) && PC->IsLocalController())
	{
		// 클라이언트에 메세지 전달
		AUserPlayerController* PlayerController = Cast<AUserPlayerController>(PC);
		if (IsValid(PlayerController))
		{
			// 상황에 따라서 메세지 만들기
			PlayerController->GetMessage(Message);
		}
		
	}
	
}

AMultiGameStateBase::AMultiGameStateBase(const FObjectInitializer& ObjectInitializer)
: Super(ObjectInitializer),
	PlayerMaxCount(2),
	GoalNumber(-1)
{
	// 일단 로비라고 가정함
	MatchState = EMatchState::Lobby;
	
	// 게임이 끝난 상태를 체크하기 때문에, 초기값을 RoundEnd로 처리함
	TurnState = ETurnState::RoundEnd;
}




void AMultiGameStateBase::InitializeLobby()
{
	MatchState = EMatchState::Lobby;

	for (APlayerState* PS : PlayerArray)
	{
		AUserPlayerState* UserPlayerState = Cast<AUserPlayerState>(PS);
		if (UserPlayerState)
		{
			UserPlayerState->bIsReady = false;
		}
	}
}

void AMultiGameStateBase::InitializeGameStart()
{
	// 숫자 선택
	MatchState = EMatchState::InGame;
	TurnState = ETurnState::ReadyToStart;

	FMemory::Memzero(GoalNumberCheckArray, sizeof(GoalNumberCheckArray));
	
	TArray<int32> NumberPool;
	for (int32 i = 0; i <= 9; ++i)
	{
		NumberPool.Add(i);
	}
	
	int32 Digits[3];

	for (int32 i = 0; i < 3; ++i)
	{
		int32 RandomIdx = FMath::RandRange(0, NumberPool.Num() - 1);
        
		Digits[i] = NumberPool[RandomIdx];
		NumberPool.RemoveAt(RandomIdx);
	}
	
	GoalNumber = (Digits[0] * 100) + (Digits[1] * 10) + Digits[2];
	
	for (int32 i = 0; i < 3; ++i)
	{
		int32 TargetNum = Digits[i];
		GoalNumberCheckArray[TargetNum] = (i + 1);
	}
	
	// Player 상태 초기화
	for (APlayerState* PS : PlayerArray)
	{
		AUserPlayerState* UserPlayerState = Cast<AUserPlayerState>(PS);
		if (UserPlayerState)
		{
			UserPlayerState->InitializePlayerGameStart();
		}
	}
	
	CurrentRound = 0;
}

void AMultiGameStateBase::InitializeRoundStart()
{
	TurnState = ETurnState::RoundStart;
	++CurrentRound;
	CurrentPlayerIndex = 0;
	
}


bool AMultiGameStateBase::CheckAllPlayersReady()
{
	bool bAllReady = true;
	
	for (APlayerState* PS : PlayerArray)
	{
		AUserPlayerState* UserPlayerState = Cast<AUserPlayerState>(PS);
		if (UserPlayerState)
		{
			if (!UserPlayerState->bIsReady)
			{
				bAllReady = false;
				break;
			}
		}
		else // UserPlayerState Casting 예외처리
		{
			bAllReady = false;
		}
	}
	
	return bAllReady;
}

void AMultiGameStateBase::SetTurnStatePlayTurn()
{
	TurnState = ETurnState::PlayerTurn;
}

void AMultiGameStateBase::SetTurnStateJudgeTurn()
{
	TurnState = ETurnState::Judging;
}

bool AMultiGameStateBase::CheckAllPlayersEliminated() const
{
	for (APlayerState* PS : PlayerArray)
	{
		AUserPlayerState* UserPlayerState = Cast<AUserPlayerState>(PS);
		if (UserPlayerState && UserPlayerState->CurrentLife > 0)
		{
			return false;
		}
	}
	return true;
}

bool AMultiGameStateBase::AdvancePlayerIndex()
{
	++CurrentPlayerIndex;
	if (CurrentPlayerIndex >= PlayerArray.Num())
	{
		return true;
	}
	return false;
}

void AMultiGameStateBase::JudgeGuess(const FString& GuessString, int32& OutStrikes, int32& OutBalls) const
{
	OutStrikes = 0;
	OutBalls = 0;

	for (int32 i = 0; i < 3; ++i)
	{
		int32 Digit = GuessString[i] - '0';
		int32 Position = GoalNumberCheckArray[Digit]; // 0이면 없는 숫자, 1~3이면 자리

		if (Position == 0)
		{
			continue;
		}
		
		if (Position == (i + 1))
		{
			OutStrikes++;
		}
		else
		{
			OutBalls++;
		}
	}
}

APlayerState* AMultiGameStateBase::GetCurrentPlayerState()
{
	
	if (!PlayerArray.IsValidIndex(CurrentPlayerIndex))
	{
		return nullptr;
	}
	
	APlayerState* TargetPlayerState = PlayerArray[CurrentPlayerIndex];
	if (TargetPlayerState)
	{
		return TargetPlayerState;
	}
	
	
	return nullptr;
}

void AMultiGameStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(AMultiGameStateBase, TurnState);
	DOREPLIFETIME(AMultiGameStateBase, MatchState);
}
