#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "OWCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UOWInteractionComponent;
class UOWVitalsComponent;

/**
 * Third-person player character.
 *
 * Input is owned by AOWPlayerController and forwarded here as plain calls, so the
 * pawn has no dependency on Enhanced Input and the controller can later redirect
 * the same bindings to a vehicle. Movement speeds and appearance are data on this
 * class; the expensive work (stamina, focus traces) runs on timers, not Tick.
 */
UCLASS()
class UNREALPROJECT_API AOWCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AOWCharacter();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UOWVitalsComponent> Vitals;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UOWInteractionComponent> Interaction;

	// ---- Movement tuning (cm/s) ----
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WalkSpeed = 280.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float RunSpeed = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float SprintSpeed = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float CrouchSpeed = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float LookSensitivity = 1.f;

	/** Set by the player controller from the user's settings. */
	UFUNCTION(BlueprintCallable, Category = "Movement")
	void SetLookSensitivity(float Value) { LookSensitivity = FMath::Clamp(Value, 0.1f, 4.f); }

	// ---- Input, forwarded by the player controller ----
	void ApplyMove(const FVector2D& Axis);
	void ApplyLook(const FVector2D& Axis);
	void StartJump();
	void StopJump();
	void StartSprint();
	void StopSprint();
	void ToggleCrouch();
	void Interact();

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsSprinting() const { return bSprintingActive; }

	/** Current planar speed in km/h, for the HUD speedometer. */
	UFUNCTION(BlueprintPure, Category = "Movement")
	float GetSpeedKmh() const;

	UFUNCTION(BlueprintPure, Category = "Components")
	UOWVitalsComponent* GetVitals() const { return Vitals; }

	UFUNCTION(BlueprintPure, Category = "Components")
	UOWInteractionComponent* GetInteraction() const { return Interaction; }

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	/** Reconciles sprint, stance and stamina with the current movement speed (10 Hz). */
	void UpdateMovementState();

	/** Set by input, cleared when stamina runs out. */
	bool bSprintRequested = false;
	bool bSprintingActive = false;

	FTimerHandle MovementStateTimer;
};
