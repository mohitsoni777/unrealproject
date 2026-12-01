#include "Character/OWVitalsComponent.h"

#include "TimerManager.h"

UOWVitalsComponent::UOWVitalsComponent()
{
	// Advanced by its own timer, never by Tick.
	PrimaryComponentTick.bCanEverTick = false;
}

void UOWVitalsComponent::BeginPlay()
{
	Super::BeginPlay();

	Health = FMath::Clamp(Health, 0.f, MaxHealth);
	Stamina = FMath::Clamp(Stamina, 0.f, MaxStamina);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			StaminaTimer, this, &UOWVitalsComponent::AdvanceStamina, FMath::Max(UpdateInterval, 0.016f), true);
	}
}

void UOWVitalsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(StaminaTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void UOWVitalsComponent::SetSprinting(bool bInSprinting)
{
	bSprinting = bInSprinting;
}

void UOWVitalsComponent::AdvanceStamina()
{
	const float Step = FMath::Max(UpdateInterval, 0.016f);
	float Next = Stamina;

	if (bSprinting && Stamina > 0.f)
	{
		Next = Stamina - StaminaDrainPerSecond * Step;
		SecondsSinceDrain = 0.f;
	}
	else
	{
		SecondsSinceDrain += Step;
		if (SecondsSinceDrain >= RegenDelaySeconds)
		{
			Next = Stamina + StaminaRegenPerSecond * Step;
		}
	}

	Next = FMath::Clamp(Next, 0.f, MaxStamina);
	if (!FMath::IsNearlyEqual(Next, Stamina))
	{
		Stamina = Next;
		OnStaminaChanged.Broadcast(Stamina, MaxStamina);
	}
}

void UOWVitalsComponent::ApplyDamage(float Amount)
{
	if (Amount <= 0.f || !IsAlive())
	{
		return;
	}

	Health = FMath::Clamp(Health - Amount, 0.f, MaxHealth);
	OnHealthChanged.Broadcast(Health, MaxHealth);
}

void UOWVitalsComponent::Heal(float Amount)
{
	if (Amount <= 0.f)
	{
		return;
	}

	Health = FMath::Clamp(Health + Amount, 0.f, MaxHealth);
	OnHealthChanged.Broadcast(Health, MaxHealth);
}
