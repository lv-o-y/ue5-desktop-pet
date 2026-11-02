// Fill out your copyright notice in the Description page of Project Settings.


#include "AFlickerLight.h"

// Sets default values
AAFlickerLight::AAFlickerLight()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	RootComponent = Light;
}

// Called when the game starts or when spawned
void AAFlickerLight::BeginPlay()
{
	Super::BeginPlay();

	GetWorld()->GetTimerManager().SetTimer(TimerHandle, [this]() {Light->SetIntensity(FMath::FRandRange(800.0f, 2000.0f));}, 2.0f, true);
	
}

// Called every frame
void AAFlickerLight::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	//const float T = GetWorld()->GetTimeSeconds();
	//const float Wave = FMath::Sin(T);
	//Light->SetIntensity(((Wave+1)/2)*1200+800);
}

