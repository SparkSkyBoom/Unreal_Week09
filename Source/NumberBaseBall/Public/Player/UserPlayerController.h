// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "UserPlayerController.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FOnPlayerNameChanged, const FString&);

/**
 * 
 */
UCLASS()
class NUMBERBASEBALL_API AUserPlayerController : public APlayerController
{
	GENERATED_BODY()
protected:
	virtual void BeginPlay() override;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="UI")
	TSubclassOf<class UUserWidget> UserWidgetClass;
	
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_SetReady(bool bNewReadyState);
	
	
public:
	FOnPlayerNameChanged OnPlayerNameChanged;
	void UpdatePlayerName(const FString& NewName);

	UFUNCTION(Client, Reliable)
	void Client_UpdatePlayerName(const FString& NewName);

	void GetMessage(const FString& Message) const;

	void RequestReady();
	void OnReadyStateChanged(bool bIsReady);
	void SetGameInputEnabled(bool bEnabled);
	void ReceiveChatMessage(const FString& SenderName, const FString& Message);
	void UpdateRemainCount(int32 Current, int32 Max);

	UFUNCTION(Server, Reliable)
	void Server_SendChat(const FString& Message);

	// 타이머 처리관련 RPC, Server에서 호출
	UFUNCTION(Client, Reliable)
	void Client_OnPlayerTurnStarted(APlayerState* TargetPlayerState, float TurnDuration);

	UFUNCTION(Client, Reliable)
	void Client_OnGameStarted();

	UFUNCTION(Client, Reliable)
	void Client_OnGameEnd();

	UFUNCTION(Server, Reliable)
	void Server_SubmitGuess(const FString& GuessString);
	
	
private:
	UPROPERTY()
	TObjectPtr<UUserWidget> MainGameUIWidget;
	
	
};
