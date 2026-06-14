// Fill out your copyright notice in the Description page of Project Settings.


#include "Player/UserPlayerState.h"

#include "Net/UnrealNetwork.h"
#include "Player/UserPlayerController.h"

AUserPlayerState::AUserPlayerState()
{
	CurrentLife = 3;
	bIsReady = false;
}

void AUserPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AUserPlayerState, bIsReady);
	DOREPLIFETIME(AUserPlayerState, CurrentLife);
}

void AUserPlayerState::InitializePlayerGameStart()
{
	CurrentLife = 3;
}

int32 AUserPlayerState::GetCurrentTryCount() const
{
	return MaxTryCount - CurrentLife;
}

int32 AUserPlayerState::GetMaxTryCount() const
{
	return MaxTryCount;
}

void AUserPlayerState::OnRep_PlayerName()
{
	Super::OnRep_PlayerName();

	AUserPlayerController* PC = Cast<AUserPlayerController>(GetPlayerController());
	if (IsValid(PC) && PC->IsLocalController())
	{
		PC->Client_UpdatePlayerName(GetPlayerName());
	}
}

void AUserPlayerState::OnRep_IsReady()
{
	AUserPlayerController* PC = Cast<AUserPlayerController>(GetPlayerController());
	if (IsValid(PC) && PC->IsLocalController())
	{
		PC->OnReadyStateChanged(bIsReady);
	}
}

void AUserPlayerState::OnRep_CurrentLife()
{
	AUserPlayerController* PC = Cast<AUserPlayerController>(GetPlayerController());
	if (IsValid(PC) && PC->IsLocalController())
	{
		PC->UpdateRemainCount(GetCurrentTryCount(), GetMaxTryCount());

		if (CurrentLife <= 0)
		{
			PC->OnReadyStateChanged(true);  // 레디버튼 숨김 유지
			PC->SetGameInputEnabled(false);
		}
	}
}
