// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "MultiGameModeBase.generated.h"

/**
 * 
 */
UCLASS()
class NUMBERBASEBALL_API AMultiGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

	AMultiGameModeBase(const FObjectInitializer& ObjectInitializer);
	
public:
	
	// 게임 준비하고, 그게 완료되었을 때 반장 권한을 가진 사람이 게임 시작을 하는 게 정석이지만,
	// 복잡성을 배제하고 방 인원 전체가 게임플레이을 한다고 고정하겠음
	// 만약에 준비된 플레이어를 제외하고 다른 사람은 관전자로서 처리한다고 하면,
	// 플레이어가 준비 할때마다 참여자 모두의 준비를 확인하고 시작하는 방식이 아니라
	// 준비와 별개로 시작할 때 모둥의 준비상태를 확인하고 게임을 진행해야 함
	void CheckAllPlayersReady();
	
	bool CheckEnoughPlayersToStart() const;

	
	/**
	 * 게임 루프 관리
	 * 
	 * GameStart
	 * -> HandleRoundStart
	 * -> HandlePlayerTurn
	 * -> NextPlayerTurn -> (HandlePlayTurn OR HandleEndTurn) OR GameEND 
	 *	-> HandleEndTurn
	 * -> GameEnd
	 **/
	
	void GameStart();
	void HandleRoundStart();
	void OnTurnTimeout();
	void HandlePlayerTurn();
	void NextPlayerTurn(int32 Strikes = 0);
	void HandleRoundEnd();
	void GameEnd(APlayerState* Winner);
	void ReturnToLobby();

private:
	int Number;
	FTimerHandle PlayerTurnTimerHandle;
	FTimerHandle GameEndTimerHandle;

protected:
	
	// 참가가 가능한 상태인지 확인을 위한 생명주기
	virtual void PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage) override;
	
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	
};
