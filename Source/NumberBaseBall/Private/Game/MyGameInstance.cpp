// Fill out your copyright notice in the Description page of Project Settings.


#include "Game/MyGameInstance.h"

void UMyGameInstance::Init()
{
	Super::Init();
	
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UMyGameInstance::HandleNetworkFailure);
	}
}

void UMyGameInstance::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType,
                                           const FString& ErrorString)
{
	if (!ErrorString.IsEmpty())
	{
		// 네트워크 오류 메세지를 전파시킴
		CachedErrorMessage = ErrorString;
	}
}
