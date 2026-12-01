#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Interaction/OWInteractable.h"
#include "OWVehicle.generated.h"

class UCameraComponent;
class USpringArmComponent;
class USkeletalMeshComponent;

/**
 * Chaos movement component with the vehicle build exposed.
 *
 * UChaosWheeledVehicleMovementComponent::CreateVehicle/CreateWheels are protected
 * and only run once, during physics-state creation - before an asynchronously
 * loaded skeletal mesh exists. That left the car as a wheel-less body that slid
 * when touched and could not drive. A derived class may call them again.
 */
UCLASS()
class UNREALPROJECT_API UOWVehicleMovement : public UChaosWheeledVehicleMovementComponent
{
	GENERATED_BODY()

public:
	/** Rebuilds the Chaos vehicle and its wheel objects from the current wheel setups. */
	void RebuildVehicle()
	{
		CreateVehicle();
	}
};

/**
 * Drivable Chaos vehicle.
 *
 * Owns its own skeletal mesh and movement component (rather than inheriting
 * AWheeledVehiclePawn) so the Chaos vehicle can be rebuilt once the mesh is ready.
 * Press E near it to drive, E again to get out.
 */
UCLASS()
class UNREALPROJECT_API AOWVehicle : public APawn, public IOWInteractable
{
	GENERATED_BODY()

public:
	AOWVehicle();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual UPawnMovementComponent* GetMovementComponent() const override;

	// ---- IOWInteractable ----
	virtual FText GetInteractionPrompt_Implementation() override;
	virtual bool CanInteract_Implementation(AActor* Interactor) override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	void ApplyThrottle(float Value);
	void ApplySteering(float Value);
	void SetHandbrake(bool bPressed);

	UFUNCTION(BlueprintPure, Category = "Vehicle")
	float GetSpeedKmh() const;

	UFUNCTION(BlueprintPure, Category = "Vehicle")
	bool IsOccupied() const { return Driver.IsValid(); }

	void ExitVehicle();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle")
	TObjectPtr<USkeletalMeshComponent> VehicleMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Vehicle")
	TObjectPtr<UOWVehicleMovement> VehicleMovement;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> ChaseCamera;

protected:
	void ConfigureWheelSetups();
	void ConfigureEngine();
	void TryBuildVehicle();
	void ApplyWheelBehaviour();

	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> Driver;

	UPROPERTY(EditAnywhere, Category = "Vehicle")
	float ExitOffset = 260.f;

	FTimerHandle BuildTimer;
	int32 BuildAttempts = 0;

	/** Last control inputs, used by the fallback drive when Chaos produces no RPM. */
	float ThrottleInput = 0.f;
	float SteerInput = 0.f;

	/** True while Chaos is not driving the car, so the fallback applies forces. */
	bool bUsingFallbackDrive = true;
};
