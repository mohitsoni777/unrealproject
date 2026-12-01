#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "OWVitalsComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWVitalsChanged, float, Value, float, MaxValue);

/**
 * Health and stamina for one actor.
 *
 * Deliberately tick-free: stamina is advanced by a repeating timer at a fixed
 * rate, so an idle actor costs nothing and the cost is bounded and measurable.
 */
UCLASS(ClassGroup = (OpenWorld), meta = (BlueprintSpawnableComponent))
class UNREALPROJECT_API UOWVitalsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UOWVitalsComponent();

	// ---- Health ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vitals|Health")
	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Vitals|Health")
	float Health = 100.f;

	// ---- Stamina ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Vitals|Stamina")
	float MaxStamina = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Vitals|Stamina")
	float Stamina = 100.f;

	UPROPERTY(EditAnywhere, Category = "Vitals|Stamina")
	float StaminaDrainPerSecond = 16.f;

	UPROPERTY(EditAnywhere, Category = "Vitals|Stamina")
	float StaminaRegenPerSecond = 22.f;

	/** Seconds after the last drain before stamina regenerates. */
	UPROPERTY(EditAnywhere, Category = "Vitals|Stamina")
	float RegenDelaySeconds = 1.1f;

	/** How often stamina is advanced. 20 Hz is smooth enough for a bar and cheap. */
	UPROPERTY(EditAnywhere, Category = "Vitals|Stamina")
	float UpdateInterval = 0.05f;

	UPROPERTY(BlueprintAssignable, Category = "Vitals")
	FOWVitalsChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Vitals")
	FOWVitalsChanged OnStaminaChanged;

	UFUNCTION(BlueprintCallable, Category = "Vitals")
	void SetSprinting(bool bInSprinting);

	UFUNCTION(BlueprintCallable, Category = "Vitals")
	bool IsSprinting() const { return bSprinting; }

	/** True while there is enough stamina to keep sprinting. */
	UFUNCTION(BlueprintCallable, Category = "Vitals")
	bool CanSprint() const { return Stamina > 0.f; }

	UFUNCTION(BlueprintCallable, Category = "Vitals")
	void ApplyDamage(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Vitals")
	void Heal(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Vitals")
	float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

	UFUNCTION(BlueprintCallable, Category = "Vitals")
	float GetStaminaPercent() const { return MaxStamina > 0.f ? Stamina / MaxStamina : 0.f; }

	UFUNCTION(BlueprintCallable, Category = "Vitals")
	bool IsAlive() const { return Health > 0.f; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void AdvanceStamina();

	FTimerHandle StaminaTimer;
	bool bSprinting = false;
	float SecondsSinceDrain = 0.f;
};
