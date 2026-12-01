#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "OWInteractionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOWFocusChanged, AActor*, FocusedActor, const FText&, Prompt);

/**
 * Finds the interactable the owner is looking at and runs it on request.
 *
 * The focus trace runs on a 10 Hz timer rather than every frame: at 60 FPS that
 * is ~500 traces per second saved per character, and a tenth of a second of
 * latency on a prompt is imperceptible.
 */
UCLASS(ClassGroup = (OpenWorld), meta = (BlueprintSpawnableComponent))
class UNREALPROJECT_API UOWInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UOWInteractionComponent();

	/** How far the owner can reach, in cm. */
	UPROPERTY(EditAnywhere, Category = "Interaction")
	float TraceDistance = 320.f;

	/** Trace sphere radius: forgiving aim, no pixel-perfect requirement. */
	UPROPERTY(EditAnywhere, Category = "Interaction")
	float TraceRadius = 12.f;

	UPROPERTY(EditAnywhere, Category = "Interaction")
	float TraceInterval = 0.1f;

	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FOWFocusChanged OnFocusChanged;

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	FText GetFocusedPrompt() const { return FocusedPrompt; }

	/** Runs the focused actor's interaction. Returns false when nothing usable is focused. */
	UFUNCTION(BlueprintCallable, Category = "Interaction")
	bool TryInteract(AActor* Interactor);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void UpdateFocus();

	FTimerHandle FocusTimer;
	TWeakObjectPtr<AActor> FocusedActor;
	FText FocusedPrompt;
};
