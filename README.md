# NumberBaseBall - Unreal Engine 멀티플레이어 숫자야구

멀티플레이어 숫자야구 게임입니다.  
데디케이트 서버를 사용하여 멀티 플레이가 가능하도록 하였습니다.

숫자야구의 경우 본래 자기 자신의 추측과 해당 결과만 볼 수 있는 쪽이 정석이지만 별다른 제약이 없었고, 3번으로는 숫자를 맞추기 어렵다고 생각하여 플레이어 전체의 추측 결과를 공유하는 쪽으로 진행하였습니다.

심리 싸움도 가능하기 때문에 그 편이 재밌다고 생각했습니다.


---

## 프로그램 주요 기능

- 서버가 **겹치지 않는 3자리 숫자**를 무작위로 생성합니다.
```C++

     AMultiGameStateBase::InitializeGameStart()
     {
          //... 생략

          // 0부터 9까지 NumberPool을 만들어서 랜덤으로 하나씩 숫자를 빼는 방식
          // 절대 중복되지 않는 세 자리 숫자가 만들어짐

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

          /* 중략 */

          // 판정을 위한 숫자 저장
          // 10칸자리 배열에 자릿수를 저장하여, index로 Ball Strike를 판별함.

          int32 GoalNumberCheckArray[10];

          for (int32 i = 0; i < 3; ++i)
          {
               int32 TargetNum = Digits[i];
               GoalNumberCheckArray[TargetNum] = (i + 1);
          }
	
          //..
     }


```



- 각 플레이어는 순서대로 3자리 숫자를 추측하고, 결과를 피드백받습니다.
  - **Strike** : 숫자와 위치가 모두 일치
  - **Ball** : 숫자는 맞지만 위치가 다름


```C++
// 참조형 사용 ->
void AMultiGameStateBase::JudgeGuess(const FString& GuessString, int32& OutStrikes, int32& OutBalls) const
{
	OutStrikes = 0;
	OutBalls = 0;

	for (int32 i = 0; i < 3; ++i)
	{
		int32 Digit = GuessString[i] - '0';
           
           // 0이면 없는 숫자, 1~3으로 첫째 자리, 둘째 자리, 셋째 자리 구분
		int32 Position = GoalNumberCheckArray[Digit]; 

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

// Client의 GameUI에서 숫자를 입력후에 버튼을 눌러 세 자리 숫자를 전달하면,
// 서버에 있는 PlayerController의 SubmitGuess를 RPC로 호출하여 판정을 받고 이를 플레이어 전원에게 전달함
void AUserPlayerController::Server_SubmitGuess_Implementation(const FString& GuessString) {

	GameState->JudgeGuess(GuessString, Strikes, Balls);

	FString StrikesBallsText = (Strikes == 0 && Balls == 0)
		? TEXT("OUT")
		: FString::Printf(TEXT("%dS %dB"), Strikes, Balls);
	FString ResultMessage = FString::Printf(TEXT("[%s] %s → %s"), *PlayerState->GetPlayerName(), *GuessString, *StrikesBallsText);
	GameState->NotifyAllMessage(ResultMessage);
}

```

- 한 게임 당 플레이어에게는 **최대 3번**의 시도 기회가 주어집니다.
```C++

void AUserPlayerState::InitializePlayerGameStart()
{
	CurrentLife = 3;
}

```


- **3 Strike** 를 먼저 달성한 플레이어가 승리합니다.

```C++
void AMultiGameModeBase::NextPlayerTurn(int32 Strikes)
{
     /* 생략 */
	if (Strikes == 3)
	{
		GameEnd(CurrentPlayerState);
		return;
	}
     /* 생략 */
}
```



- 모든 플레이어가 기회를 소진하면 **무승부** 처리됩니다.
```C++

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

/// NextPlayerTurn
if (MultiGameStateBase->CheckAllPlayersEliminated())
{
     HandleRoundEnd();
     return;
}


//// HandleRoundEnd
MultiGameStateBase->TurnState = ETurnState::RoundEnd;
GameEnd(nullptr);

```


- 각 플레이어의 턴은 **30초** 제한이 있으며, 시간 초과 시 자동으로 다음 차례로 넘어갑니다.

```C++


void AMultiGameModeBase::HandlePlayerTurn()
{
     /* 생략 */
     
     // 타이머 설정
     GetWorldTimerManager().SetTimer(
          PlayerTurnTimerHandle, 
          this, 
          &AMultiGameModeBase::OnTurnTimeout, 
          TurnDuration, 
          false
     );


     // 플레이어의 타이머 동기화
     for (APlayerState* PS : MultiGameStateBase->PlayerArray)
	{
		AUserPlayerController* UserPlayerController = Cast<AUserPlayerController>(PS->GetOwner());
		if (UserPlayerController)
		{
			UserPlayerController->Client_OnPlayerTurnStarted(PlayerState, TurnDuration);
		}
	}
}

void AMultiGameModeBase::OnTurnTimeout()
{
	NextPlayerTurn();
}



// Client_OnPlayerTurnStarted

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


// Custom UserWidget으로 넘겨서 시간과 어떤 플레이어의 턴인지 표시함.
// 각 플레이어 입장에서 실행되기 때문에 남은 시간에서 서버와 오차가 발생하여 클라이언트 입장에서는 시간이 남아있는데 끝나있는 상황이 발생할 수도 있음
// 턴 종료 판정은 서버에서 이뤄지기 때문에 클라이언트에서 시간을 조작하진 못함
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


```


---

## 게임 플로우

```
[로비 대기]
  └─ 모든 플레이어 Ready 확인
       └─ [GameStart] 목표 숫자 생성 및 플레이어 상태 초기화
            └─ [RoundStart] 플레이어 순서 초기화
                 └─ [PlayerTurn] 현재 플레이어 입력 대기 (시간 제한)
                      ├─ 3 Strike → [GameEnd] 승리 처리
                      ├─ 기회 소진 (추측 OR 시간초과) → [다음 플레이어 턴]
                      ├─ 전원 기회 소진 → [RoundEnd] → 무승부 처리
                      └─ 시간 초과 → [다음 플레이어 턴]
                           └─ 게임 종료 후 일정시간 대기 후 로비 상태 복귀
```

---

## 구현 내용

### 클래스 구조

| 클래스 | 역할 |
|---|---|
| `AMultiGameModeBase` | 게임 루프 전체 제어 (서버 전용) |
| `AMultiGameStateBase` | 게임 상태 관리 및 클라이언트 동기화 |
| `AUserPlayerController` | 클라이언트 입력 처리 및 UI 연결 |
| `AUserPlayerState` | 플레이어별 준비 상태 관리 |

### 프로그램 전체 상태 (EMatchState)

```
Lobby → InGame → GameResult

Lobby : 준비하지 않은 경우, 준비 버튼을 누를 수 있음. 모든 플레이어가 준비 상태가 되면 게임이 시작됨.

InGame : 게임이 진행되는 단계

GameResult : 게임이 끝나고 로비로 복귀하기 직전까지의 상태

```

### 게임 안에서의 턴 상태 (ETurnState)

```
ReadyToStart → RoundStart → PlayerTurn → Judging → RoundEnd

ReadyToStart : 게임 시작 전 준비상태. 플레이어 시도 횟수를 초기화하거나 랜덤 숫자를 선별하는 등

RoundStart : 라운드 시작, 순서대로 PlayerTurn이 실행됨

PlayerTurn : 플레이어 턴이 진행되며, AMultiGameModeBase에 있는 NextPlayerTurn에 의해 다음 플레이어 턴으로 변경되거나 게임 종료 상태가 됨.

Judging : 플레이어 턴 중에, 플레이어가 입력을 해서 해당 상황에 맞는 결과 처리 상태


```

그 밖의 기타 내용

Level을 GameTitle과 LobbyAndPlay로 나눔

Server Default Map은 LobbyAndPlay
Game Default Map은 GameTitle

인원 수 제한을 목적으로 현재 2명 이상이 접속 한 경우 PreLogin측에서 ErrorMessage를 띄워서 자리가 있을 때까지 접속을 막음. 하지만, 접속이 막힌 클라이언트 입장에서 별도의 오류 표시가 없으므로 사실상 미완성.

이걸 추후 고친다면? 우선 접속이 막힌 Client의 경우 왜 막혔는지 볼 수 있어야 하고,
현재 구조에서는 관전자 취급이 따로 없기 때문에 게임의 중간에 난입한 플레이어가 있는 경우 곤란해질 수 있음. 따라서 게임 중에는 이 레벨에 들어오지 않도록 막지 않을까 생각함.



---

## 프로젝트 구조

```
Source/NumberBaseBall/
├── Public/
│   ├── Game/
│   │   ├── MultiGameModeBase.h
│   │   ├── MultiGameStateBase.h
│   ├── Player/
│   │   ├── UserPlayerController.h
│   │   └── UserPlayerState.h
│   └── UI/
│       └── MainGameUI.h
└── Private/
    ├── Game/
    │   ├── MultiGameModeBase.cpp
    │   ├── MultiGameStateBase.cpp    
    ├── Player/
    │   ├── UserPlayerController.cpp
    │   └── UserPlayerState.cpp
    └── UI/
        └── MainGameUI.cpp
```

