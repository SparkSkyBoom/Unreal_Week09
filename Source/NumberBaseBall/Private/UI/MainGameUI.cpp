// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/MainGameUI.h"

#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Player/UserPlayerController.h"
#include "Player/UserPlayerState.h"

void UMainGameUI::NativeConstruct()
{
	Super::NativeConstruct();

	AUserPlayerController* PC = Cast<AUserPlayerController>(GetOwningPlayer());
	if (IsValid(PC))
	{
		AUserPlayerState* PS = PC->GetPlayerState<AUserPlayerState>();
		if (IsValid(PS) && !PS->GetPlayerName().IsEmpty())
		{
			SetPlayerName(PS->GetPlayerName());
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("[MainGameUI] NativeConstruct - ButtonReady: %s"), ButtonReady ? TEXT("Valid") : TEXT("NULL"));

	if (ButtonReady)
	{
		ButtonReady->OnClicked.AddDynamic(this, &UMainGameUI::OnReadyClicked);
	}

	if (Button_SendGame)
	{
		Button_SendGame->OnClicked.AddDynamic(this, &UMainGameUI::OnSendGameClicked);
	}

	if (Button_SendChat)
	{
		Button_SendChat->OnClicked.AddDynamic(this, &UMainGameUI::OnSendChatClicked);
	}

	SetGameInputEnabled(false);
}

void UMainGameUI::SetPlayerName(const FString& PlayerName) const
{
	if (PlayerNameTextBlock)
	{
		PlayerNameTextBlock->SetText(FText::FromString(PlayerName));
	}
}

void UMainGameUI::AddResultMessage(const FString& Message)
{
	if (!ResultList)
	{
		return;
	}

	UTextBlock* TextBlock = NewObject<UTextBlock>(this);
	TextBlock->SetText(FText::FromString(Message));
	ResultList->AddChild(TextBlock);
	ResultList->ScrollToEnd();
}

void UMainGameUI::SetGameInputEnabled(bool bEnabled)
{
	if (InputGamePlay)
	{
		InputGamePlay->SetIsEnabled(bEnabled);
	}

	if (Button_SendGame)
	{
		Button_SendGame->SetIsEnabled(bEnabled);
	}
}

void UMainGameUI::OnSendGameClicked()
{
	if (!InputGamePlay)
	{
		return;
	}

	FString GuessString = InputGamePlay->GetText().ToString();

	if (GuessString.Len() != 3)
	{
		AddResultMessage(TEXT("세 자리 숫자를 입력해주세요."));
		return;
	}

	for (TCHAR Ch : GuessString)
	{
		if (!FChar::IsDigit(Ch))
		{
			AddResultMessage(TEXT("숫자만 입력해주세요."));
			return;
		}
	}

	if (GuessString[0] == GuessString[1] || GuessString[1] == GuessString[2] || GuessString[0] == GuessString[2])
	{
		AddResultMessage(TEXT("중복되지 않는 숫자를 입력해주세요."));
		return;
	}

	AUserPlayerController* PC = Cast<AUserPlayerController>(GetOwningPlayer());
	if (IsValid(PC))
	{
		PC->Server_SubmitGuess(GuessString);
		InputGamePlay->SetText(FText::GetEmpty());
	}
}

void UMainGameUI::SetReadyButtonVisible(bool bVisible)
{
	if (ButtonReady)
	{
		ButtonReady->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
	}
}

void UMainGameUI::OnReadyClicked()
{
	UE_LOG(LogTemp, Warning, TEXT("[MainGameUI] OnReadyClicked"));

	AUserPlayerController* PC = Cast<AUserPlayerController>(GetOwningPlayer());
	if (IsValid(PC))
	{
		UE_LOG(LogTemp, Warning, TEXT("[MainGameUI] PC Valid, calling RequestReady"));
		PC->RequestReady();
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("[MainGameUI] PC Cast Failed"));
	}
}

void UMainGameUI::AddChatMessage(const FString& SenderName, const FString& Message)
{
	if (!ChattingBox)
	{
		return;
	}

	FString ChatLine = FString::Printf(TEXT("[%s] %s"), *SenderName, *Message);
	UTextBlock* TextBlock = NewObject<UTextBlock>(this);
	TextBlock->SetText(FText::FromString(ChatLine));
	ChattingBox->AddChild(TextBlock);
	ChattingBox->ScrollToEnd();
}

void UMainGameUI::StopTurnTimer()
{
	GetWorld()->GetTimerManager().ClearTimer(TurnTimerHandle);
	if (Timer)
	{
		Timer->SetText(FText::GetEmpty());
	}
}

void UMainGameUI::StartTurnTimer(const FString& PlayerName, float Duration)
{
	StopTurnTimer();

	CurrentTurnPlayerName = PlayerName;
	RemainingSeconds = FMath::FloorToInt(Duration);

	if (Timer)
	{
		FString TimerText = FString::Printf(TEXT("[현재 %s의 턴] 남은시간 : %d 초"), *CurrentTurnPlayerName, RemainingSeconds);
		Timer->SetText(FText::FromString(TimerText));
	}

	GetWorld()->GetTimerManager().SetTimer(TurnTimerHandle, this, &UMainGameUI::OnTimerTick, 1.0f, true);
}

void UMainGameUI::OnTimerTick()
{
	if (RemainingSeconds > 0)
	{
		--RemainingSeconds;
	}

	if (Timer)
	{
		FString TimerText = FString::Printf(TEXT("[현재 %s의 턴] 남은시간 : %d 초"), *CurrentTurnPlayerName, RemainingSeconds);
		Timer->SetText(FText::FromString(TimerText));
	}

	if (RemainingSeconds <= 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(TurnTimerHandle);
	}
}

void UMainGameUI::UpdateRemainCount(int32 Current, int32 Max)
{
	if (RemainCount)
	{
		RemainCount->SetText(FText::FromString(FString::Printf(TEXT("[%d / %d]"), Current, Max)));
	}
}

void UMainGameUI::OnSendChatClicked()
{
	if (!InputChatting)
	{
		return;
	}

	FString Message = InputChatting->GetText().ToString();
	if (Message.IsEmpty())
	{
		return;
	}

	AUserPlayerController* PC = Cast<AUserPlayerController>(GetOwningPlayer());
	if (IsValid(PC))
	{
		PC->Server_SendChat(Message);
		InputChatting->SetText(FText::GetEmpty());
	}
}
