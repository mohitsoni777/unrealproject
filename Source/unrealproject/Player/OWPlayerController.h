#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "OWPlayerController.generated.h"

class AOWCharacter;
class SOWPlayerHud;
class SOWMainMenu;
class SOWPauseMenu;
class SOWSettingsPanel;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

/**
 * Owns player input and every screen of the interface.
 *
 * Input lives on the controller (always in the input stack) so the same bindings
 * can later be redirected to a vehicle. Screens are Slate widgets created in code;
 * the controller decides which one is up and which input mode goes with it.
 */
UCLASS()
class UNREALPROJECT_API AOWPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AOWPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** True while any menu is up; gameplay input stays bound but the game is paused. */
	UFUNCTION(BlueprintPure, Category = "UI")
	bool IsMenuOpen() const;

	/** Console hook (type "SkipMenu") to close the title screen, e.g. for automated tests. */
	UFUNCTION(Exec, Category = "UI")
	void SkipMenu();

protected:
	enum class EScreen : uint8
	{
		Game,
		MainMenu,
		Pause,
		Settings
	};

	void BuildInputObjects();
	void ApplyInputMappingContext();

	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnJumpStarted(const FInputActionValue& Value);
	void OnJumpCompleted(const FInputActionValue& Value);
	void OnSprintStarted(const FInputActionValue& Value);
	void OnSprintCompleted(const FInputActionValue& Value);
	void OnCrouchStarted(const FInputActionValue& Value);
	void OnInteractStarted(const FInputActionValue& Value);
	void OnPauseStarted(const FInputActionValue& Value);

	AOWCharacter* GetOWCharacter() const;

	/** Any pawn driven by a Chaos vehicle component (ours or Epic's Blueprint). */
	static class UChaosWheeledVehicleMovementComponent* GetVehicleMovement(APawn* Pawn);
	bool TryEnterNearbyVehicle();
	void ExitCurrentVehicle();

	// ---- screens ----
	void ShowScreen(EScreen Screen, bool bFromMainMenu = false);
	void HideScreens();
	void CreateHud(AOWCharacter* PlayerCharacter);
	void RemoveHud();

	EScreen CurrentScreen = EScreen::Game;
	bool bSettingsFromMainMenu = false;

	UPROPERTY(Transient) TObjectPtr<UInputMappingContext> MappingContext;
	UPROPERTY(Transient) TObjectPtr<UInputAction> MoveAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> LookAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> SprintAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> CrouchAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(Transient) TObjectPtr<UInputAction> PauseAction;

	TSharedPtr<SOWPlayerHud> Hud;

	/** The character waiting on foot while the player drives. */
	TWeakObjectPtr<AOWCharacter> StoredDriver;
	TSharedPtr<SWidget> CurrentScreenWidget;
};
