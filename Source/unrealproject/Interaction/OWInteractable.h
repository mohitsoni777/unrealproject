#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "OWInteractable.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UOWInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 * Anything the player can look at and use: doors, vehicles, shops, pickups.
 * Implemented in C++ or in Blueprint; the interaction component only needs the interface.
 */
class UNREALPROJECT_API IOWInteractable
{
	GENERATED_BODY()

public:
	/** Shown in the HUD when this actor is focused, e.g. "Open door". */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractionPrompt();
	virtual FText GetInteractionPrompt_Implementation() { return FText::FromString(TEXT("Use")); }

	/** Whether the prompt should show at all right now. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool CanInteract(AActor* Interactor);
	virtual bool CanInteract_Implementation(AActor* Interactor) { return true; }

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Interact(AActor* Interactor);
	virtual void Interact_Implementation(AActor* Interactor) {}
};
