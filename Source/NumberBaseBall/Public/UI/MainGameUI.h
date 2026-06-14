// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MainGameUI.generated.h"

class UTextBlock;
class UScrollBox;
class UEditableTextBox;
class UButton;

UCLASS()
class NUMBERBASEBALL_API UMainGameUI : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetPlayerName(const FString& PlayerName) const;
	void AddResultMessage(const FString& Message);
	void AddChatMessage(const FString& SenderName, const FString& Message);
	void SetGameInputEnabled(bool bEnabled);
	void SetReadyButtonVisible(bool bVisible);
	void StartTurnTimer(const FString& PlayerName, float Duration);
	void StopTurnTimer();
	void UpdateRemainCount(int32 Current, int32 Max);

protected:
	virtual void NativeConstruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PlayerNameTextBlock;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ButtonReady;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> ResultList;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> InputGamePlay;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_SendGame;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> ChattingBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> InputChatting;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_SendChat;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Timer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RemainCount;

private:
	UFUNCTION()
	void OnReadyClicked();

	UFUNCTION()
	void OnSendGameClicked();

	UFUNCTION()
	void OnSendChatClicked();

	UFUNCTION()
	void OnTimerTick();

	FTimerHandle TurnTimerHandle;
	FString CurrentTurnPlayerName;
	int32 RemainingSeconds;
};
