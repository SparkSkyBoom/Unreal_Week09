// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/UserPlayerController.h"

#include "Blueprint/UserWidget.h"
#include "Game/MultiGameModeBase.h"
#include "Game/MultiGameStateBase.h"
#include "UI/MainGameUI.h"

#include "Player/UserPlayerState.h"

void AUserPlayerController::BeginPlay()
{
	Super::BeginPlay();
	
	if (IsLocalController() && UserWidgetClass)
	{
		MainGameUIWidget = CreateWidget<UUserWidget>(this, UserWidgetClass);
		if (MainGameUIWidget)
		{
			MainGameUIWidget->AddToViewport();
		}

		bShowMouseCursor = true;

		FInputModeUIOnly InputMode;
		if (MainGameUIWidget)
		{
			InputMode.SetWidgetToFocus(MainGameUIWidget->TakeWidget());
		}
		SetInputMode(InputMode);
	}
}

// 클라이언트 -> 서버 호출 RPC이므로, 안에서 별도로 서버에서 동작하는지 확인하지 않음
void AUserPlayerController::Server_SetReady_Implementation(bool bReadyState)
{
	UE_LOG(LogTemp, Warning, TEXT("[Server] Server_SetReady_Implementation: %s"), bReadyState ? TEXT("Ready") : TEXT("NotReady"));

	AMultiGameModeBase* GameMode = Cast<AMultiGameModeBase>(GetWorld()->GetAuthGameMode());
	if (!GameMode)
	{
		return;
	}

	if (!GameMode->CheckEnoughPlayersToStart())
	{
		GetMessage(TEXT("최소 둘 이상의 플레이어가 필요합니다."));
		return;
	}

	AUserPlayerState* UserPlayerState = GetPlayerState<AUserPlayerState>();
	if (IsValid(UserPlayerState))
	{
		UserPlayerState->bIsReady = bReadyState;

		AMultiGameStateBase* GameState = GetWorld()->GetGameState<AMultiGameStateBase>();
		if (bReadyState && IsValid(GameState))
		{
			FString ReadyMessage = FString::Printf(TEXT("%s 레디 완료했습니다."), *UserPlayerState->GetPlayerName());
			GameState->NotifyAllMessage(ReadyMessage);
			GameMode->CheckAllPlayersReady();
		}
	}
	
}

bool AUserPlayerController::Server_SetReady_Validate(bool bNewReadyState)
{
	
	// TODO:: 플레이어 이름 등, 레디 전에 설정을 요구할 수도 있음
	return true;
}

void AUserPlayerController::UpdatePlayerName(const FString& NewName)
{
	AUserPlayerState* UserPlayerState = GetPlayerState<AUserPlayerState>();
	if (IsValid(UserPlayerState))
	{
		UserPlayerState->SetPlayerName(NewName);
	}

	Client_UpdatePlayerName(NewName);
}

void AUserPlayerController::Client_UpdatePlayerName_Implementation(const FString& NewName)
{
	UMainGameUI* MainGameUI = Cast<UMainGameUI>(MainGameUIWidget);
	if (IsValid(MainGameUI))
	{
		MainGameUI->SetPlayerName(NewName);
	}
}

void AUserPlayerController::RequestReady()
{
	Server_SetReady(true);
}

void AUserPlayerController::OnReadyStateChanged(bool bIsReady)
{
	UMainGameUI* MainGameUI = Cast<UMainGameUI>(MainGameUIWidget);
	if (IsValid(MainGameUI))
	{
		MainGameUI->SetReadyButtonVisible(!bIsReady);
	}
}

void AUserPlayerController::UpdateRemainCount(int32 Current, int32 Max)
{
	UMainGameUI* MainGameUI = Cast<UMainGameUI>(MainGameUIWidget);
	if (IsValid(MainGameUI))
	{
		MainGameUI->UpdateRemainCount(Current, Max);
	}
}

void AUserPlayerController::ReceiveChatMessage(const FString& SenderName, const FString& Message)
{
	UMainGameUI* MainGameUI = Cast<UMainGameUI>(MainGameUIWidget);
	if (IsValid(MainGameUI))
	{
		MainGameUI->AddChatMessage(SenderName, Message);
	}
}

void AUserPlayerController::Server_SendChat_Implementation(const FString& Message)
{
	AUserPlayerState* PS = GetPlayerState<AUserPlayerState>();
	AMultiGameStateBase* GameState = GetWorld()->GetGameState<AMultiGameStateBase>();
	if (IsValid(PS) && IsValid(GameState))
	{
		GameState->NotifyAllChat(PS->GetPlayerName(), Message);
	}
}

void AUserPlayerController::SetGameInputEnabled(bool bEnabled)
{
	UMainGameUI* MainGameUI = Cast<UMainGameUI>(MainGameUIWidget);
	if (IsValid(MainGameUI))
	{
		MainGameUI->SetGameInputEnabled(bEnabled);
	}
}

void AUserPlayerController::GetMessage(const FString& Message) const
{
	UMainGameUI* MainGameUI = Cast<UMainGameUI>(MainGameUIWidget);
	if (IsValid(MainGameUI))
	{
		MainGameUI->AddResultMessage(Message);
	}
}

void AUserPlayerController::Client_OnPlayerTurnStarted_Implementation(APlayerState* TargetPlayerState,
	float TurnDuration)
{
	bool bIsMyTurn = (TargetPlayerState == PlayerState);

	UMainGameUI* MainGameUI = Cast<UMainGameUI>(MainGameUIWidget);
	if (IsValid(MainGameUI))
	{
		MainGameUI->SetGameInputEnabled(bIsMyTurn);

		FString TurnMessage = bIsMyTurn
			? TEXT("내 차례입니다! 숫자를 입력하세요.")
			: FString::Printf(TEXT("%s의 차례입니다."), *TargetPlayerState->GetPlayerName());

		MainGameUI->AddResultMessage(TurnMessage);
		MainGameUI->StartTurnTimer(TargetPlayerState->GetPlayerName(), TurnDuration);
	}
}

void AUserPlayerController::Client_OnGameStarted_Implementation()
{
	UpdateRemainCount(0, AUserPlayerState::MaxTryCount);
}

void AUserPlayerController::Client_OnGameEnd_Implementation()
{
	UMainGameUI* MainGameUI = Cast<UMainGameUI>(MainGameUIWidget);
	if (IsValid(MainGameUI))
	{
		MainGameUI->StopTurnTimer();
	}
}

void AUserPlayerController::Server_SubmitGuess_Implementation(const FString& GuessString)
{
	AMultiGameStateBase* GameState = GetWorld()->GetGameState<AMultiGameStateBase>();
	if (!GameState)
	{
		return;
	}
	
	if (GameState->GetCurrentPlayerState() != PlayerState)
	{
		return;
	}
	
	int32 Strikes = 0;
	int32 Balls = 0;
	GameState->JudgeGuess(GuessString, Strikes, Balls);

	FString StrikesBallsText = (Strikes == 0 && Balls == 0)
		? TEXT("OUT")
		: FString::Printf(TEXT("%dS %dB"), Strikes, Balls);
	FString ResultMessage = FString::Printf(TEXT("[%s] %s → %s"), *PlayerState->GetPlayerName(), *GuessString, *StrikesBallsText);
	GameState->NotifyAllMessage(ResultMessage);

	AMultiGameModeBase* GameMode = Cast<AMultiGameModeBase>(GetWorld()->GetAuthGameMode());
	if (GameMode)
	{
		GameMode->NextPlayerTurn(Strikes);
	}
}

