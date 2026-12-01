#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "Interaction/OWInteractable.h"
#include "OWVehicle.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UChaosWheeledVehicleMovementComponent;

/**
 * Drivable Chaos vehicle.
 *
 * The player looks at it, presses E, and possesses it; pressing E again climbs out
 * and control returns to the character. Wheels are configured in code from the
 * car's own bone names (Phys_Wheel_FL and friends), so no Blueprint setup is
 * needed and the vehicle works straight from a level placement.
 */
UCLASS()
class UNREALPROJECT_API AOWVehicle : public AWheeledVehiclePawn, public IOWInteractable
{
	GENERATED_BODY()

public:
	AOWVehicle();

	virtual void BeginPlay() override;

	// ---- IOWInteractable ----
	virtual FText GetInteractionPrompt_Implementation() override;
	virtual bool CanInteract_Implementation(AActor* Interactor) override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	/** Called by the controller when the player is driving. */
	void ApplyThrottle(float Value);
	void ApplySteering(float Value);
	void SetHandbrake(bool bPressed);

	UFUNCTION(BlueprintPure, Category = "Vehicle")
	float GetSpeedKmh() const;

	UFUNCTION(BlueprintPure, Category = "Vehicle")
	bool IsOccupied() const { return Driver.IsValid(); }

	/** Puts the driver back on their feet beside the car. */
	void ExitVehicle();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> ChaseCamera;

protected:
	/** Wheel bones are registered in the constructor, before physics initialises. */
	void ConfigureWheelSetups();
	bool ConfigureWheels();
	void ConfigureEngine();
	void TryConfigureWheels();

	FTimerHandle WheelInitTimer;

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> Driver;

	/** Where the driver is dropped when leaving. */
	UPROPERTY(EditAnywhere, Category = "Vehicle")
	float ExitOffset = 260.f;
};
