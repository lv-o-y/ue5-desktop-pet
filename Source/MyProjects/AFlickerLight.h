// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include "Components/PointLightComponent.h"
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AFlickerLight.generated.h"

UCLASS()
class MYPROJECTS_API AAFlickerLight : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AAFlickerLight();

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
private:
	UPROPERTY()
	UPointLightComponent* Light;
	FTimerHandle TimerHandle;
};
