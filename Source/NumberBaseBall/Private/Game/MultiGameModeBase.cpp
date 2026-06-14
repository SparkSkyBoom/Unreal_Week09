// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/MultiGameModeBase.h"
#include "Game/MultiGameStateBase.h"

#include "Player/UserPlayerController.h"
#include "Player/UserPlayerState.h"

AMultiGameModeBase::AMultiGameModeBase(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer),
	Number(0)
{
	GameStateClass = AMultiGameStateBase::StaticClass();
	PlayerControllerClass = AUserPlayerController::StaticClass();
	PlayerStateClass = AUserPlayerState::StaticClass();
	PrimaryActorTick.bCanEverTick = false;
}




void AMultiGameModeBase::CheckAllPlayersReady()
{
	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (MultiGameStateBase)
	{
		if (MultiGameStateBase->CheckAllPlayersReady())
		{
			// 게임 시작페이즈로 변경
			GameStart();
		}
		else
		{
			// TODO:: Client에선 게임 시작 실패했다고 해도 다시 Ready를 하면 되는거니까 임시적으로 따로 예외처리를
			// 진행하지 않음. 하지만, 게임 시작에 실패했다던가 식으로 보여주는 구조도 고려 할 법함.
		}
	}
}

bool AMultiGameModeBase::CheckEnoughPlayersToStart() const
{
	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (MultiGameStateBase)
	{
		return MultiGameStateBase->PlayerArray.Num() >= 2;
	}
	
	
	return false;
}

void AMultiGameModeBase::GameStart()
{
	// 게임 시작을 위한 초기화
		// 랜덤 숫자를 선정해야 함.
		// 플레이어의 맞출 수 있는 횟수를 3회로 초기화 해야 함
		// HandleRoundStart로 넘김
	
	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (!MultiGameStateBase)
	{
		// 이 상황이 언제 발생할지 더 나아가 만약 이러한 상황이 발생시 어떻게 상태를 정상적으로 복구할 수 있을지 모르겠음 
		return;
	}
	MultiGameStateBase->InitializeGameStart();

	for (APlayerState* PS : MultiGameStateBase->PlayerArray)
	{
		AUserPlayerController* PC = Cast<AUserPlayerController>(PS->GetOwner());
		if (IsValid(PC))
		{
			PC->Client_OnGameStarted();
		}
	}

	HandleRoundStart();
	
}

void AMultiGameModeBase::HandleRoundStart()
{
	// 라운트 시작을 위한 초기화
		// 플레이어 시작 숫자를 다시 0으로 설정함
	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (!MultiGameStateBase)
	{
		return;
	}
	MultiGameStateBase->InitializeRoundStart();
	HandlePlayerTurn();
	
}

void AMultiGameModeBase::OnTurnTimeout()
{
	NextPlayerTurn();
}

void AMultiGameModeBase::HandlePlayerTurn()
{
	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (!MultiGameStateBase)
	{
		return;
	}
	
	
	
	APlayerState* PlayerState = MultiGameStateBase->GetCurrentPlayerState();
	if (PlayerState == nullptr)
	{
		NextPlayerTurn();
		return;
	}

	AUserPlayerState* UserPlayerState = Cast<AUserPlayerState>(PlayerState);
	if (IsValid(UserPlayerState) && UserPlayerState->CurrentLife <= 0)
	{
		bool bRoundOver = MultiGameStateBase->AdvancePlayerIndex();
		if (bRoundOver)
		{
			HandleRoundStart();
		}
		else
		{
			HandlePlayerTurn();
		}
		return;
	}

	MultiGameStateBase->SetTurnStatePlayTurn();
	
	float TurnDuration = 30.0f;
	
	GetWorldTimerManager().SetTimer(
		PlayerTurnTimerHandle, 
		this, 
		&AMultiGameModeBase::OnTurnTimeout, 
		TurnDuration, 
		false
	);
	
	for (APlayerState* PS : MultiGameStateBase->PlayerArray)
	{
		AUserPlayerController* UserPlayerController = Cast<AUserPlayerController>(PS->GetOwner());
		if (UserPlayerController)
		{
			UserPlayerController->Client_OnPlayerTurnStarted(PlayerState, TurnDuration);
		}
	}
}

void AMultiGameModeBase::NextPlayerTurn(int32 Strikes)
{
	GetWorldTimerManager().ClearTimer(PlayerTurnTimerHandle);

	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (!MultiGameStateBase)
	{
		return;
	}

	APlayerState* CurrentPlayerState = MultiGameStateBase->GetCurrentPlayerState();

	if (Strikes == 3)
	{
		GameEnd(CurrentPlayerState);
		return;
	}

	AUserPlayerState* UserPlayerState = Cast<AUserPlayerState>(CurrentPlayerState);
	if (IsValid(UserPlayerState))
	{
		--UserPlayerState->CurrentLife;
	}

	if (MultiGameStateBase->CheckAllPlayersEliminated())
	{
		HandleRoundEnd();
		return;
	}

	bool bRoundOver = MultiGameStateBase->AdvancePlayerIndex();
	if (bRoundOver)
	{
		HandleRoundStart();
	}
	else
	{
		HandlePlayerTurn();
	}
}

void AMultiGameModeBase::HandleRoundEnd()
{
	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (!MultiGameStateBase)
	{
		return;
	}

	MultiGameStateBase->TurnState = ETurnState::RoundEnd;
	GameEnd(nullptr);
}

void AMultiGameModeBase::GameEnd(APlayerState* Winner)
{
	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (!MultiGameStateBase)
	{
		return;
	}

	MultiGameStateBase->MatchState = EMatchState::GameResult;

	FString ResultMessage;
	if (Winner)
	{
		ResultMessage = FString::Printf(TEXT("%s 승리!"), *Winner->GetPlayerName());
	}
	else
	{
		ResultMessage = TEXT("무승부!");
	}

	MultiGameStateBase->NotifyAllMessage(ResultMessage);

	for (APlayerState* PS : MultiGameStateBase->PlayerArray)
	{
		AUserPlayerController* PC = Cast<AUserPlayerController>(PS->GetOwner());
		if (IsValid(PC))
		{
			PC->Client_OnGameEnd();
		}
	}

	GetWorldTimerManager().SetTimer(
		GameEndTimerHandle,
		this,
		&AMultiGameModeBase::ReturnToLobby,
		5.0f,
		false
	);
}

void AMultiGameModeBase::ReturnToLobby()
{
	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (!MultiGameStateBase)
	{
		return;
	}

	MultiGameStateBase->InitializeLobby();
	MultiGameStateBase->NotifyAllMessage(TEXT("모든 플레이어가 준비를 마치면 시작합니다."));

}


void AMultiGameModeBase::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId,
                                  FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);
	
	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (MultiGameStateBase && MultiGameStateBase->PlayerArray.Num() >= MultiGameStateBase->PlayerMaxCount)
	{
		// ErrorMessage의 상태에 따라, 입장 성공과 실패를 판단하므로 값을 씀.
		ErrorMessage = TEXT("ROOM_IS_FULL");
		return; 
	}
	
}

void AMultiGameModeBase::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);
	
	++Number;
	FString NewPlayerName = FString::Printf(TEXT("Player%d"), Number);

	AMultiGameStateBase* MultiGameStateBase = GetGameState<AMultiGameStateBase>();
	if (IsValid(MultiGameStateBase))
	{
		AUserPlayerController* PlayerController = Cast<AUserPlayerController>(NewPlayer);
		if (IsValid(PlayerController))
		{
			PlayerController->UpdatePlayerName(NewPlayerName);
			UE_LOG(LogGameMode, Log, TEXT("Success Cast"));
		}
		else
		{
			UE_LOG(LogGameMode, Log, TEXT("Failed Cast"));	
		}
		
		MultiGameStateBase->NotifyAllMessage(FString::Printf(TEXT("NewPlayer %s is Joined"), *NewPlayerName));
	}
	
}




void AMultiGameModeBase::Logout(AController* Exiting)
{
	Super::Logout(Exiting);
	
}
