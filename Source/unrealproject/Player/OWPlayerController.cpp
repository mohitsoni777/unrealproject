#include "Player/OWPlayerController.h"

#include "Character/OWCharacter.h"
#include "Vehicles/OWVehicle.h"
#include "UI/OWPlayerHud.h"
#include "UI/OWUISettings.h"
#include "UI/SOWMenus.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputSubsystemInterface.h"
#include "EnhancedPlayerInput.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/SWidget.h"

#define LOCTEXT_NAMESPACE "OWPlayerController"

AOWPlayerController::AOWPlayerController()
{
	// The controller MUST tick: APlayerController::TickActor is what calls
	// TickPlayerInput, which processes the input stack and fires Enhanced Input
	// bindings. Disabling tick here makes every key event arrive and do nothing.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	bShowMouseCursor = false;
}

// ---------------------------------------------------------------- input

void AOWPlayerController::BuildInputObjects()
{
	if (MappingContext)
	{
		return;
	}

	MoveAction = NewObject<UInputAction>(this, TEXT("IA_Move"));
	MoveAction->ValueType = EInputActionValueType::Axis2D;

	LookAction = NewObject<UInputAction>(this, TEXT("IA_Look"));
	LookAction->ValueType = EInputActionValueType::Axis2D;

	JumpAction = NewObject<UInputAction>(this, TEXT("IA_Jump"));
	JumpAction->ValueType = EInputActionValueType::Boolean;

	SprintAction = NewObject<UInputAction>(this, TEXT("IA_Sprint"));
	SprintAction->ValueType = EInputActionValueType::Boolean;

	CrouchAction = NewObject<UInputAction>(this, TEXT("IA_Crouch"));
	CrouchAction->ValueType = EInputActionValueType::Boolean;

	InteractAction = NewObject<UInputAction>(this, TEXT("IA_Interact"));
	InteractAction->ValueType = EInputActionValueType::Boolean;

	PauseAction = NewObject<UInputAction>(this, TEXT("IA_Pause"));
	PauseAction->ValueType = EInputActionValueType::Boolean;

	// UInputAction ignores input while the game is paused unless this is set; the
	// pause menu itself is driven while the world is paused.
	for (UInputAction* Action : { MoveAction.Get(), LookAction.Get(), JumpAction.Get(),
								  SprintAction.Get(), CrouchAction.Get(), InteractAction.Get(),
								  PauseAction.Get() })
	{
		if (Action)
		{
			Action->bTriggerWhenPaused = true;
		}
	}

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Default"));

	// WASD -> 2D axis: W/S land on Y (forward), A/D on X (right).
	{
		FEnhancedActionKeyMapping& W = MappingContext->MapKey(MoveAction, EKeys::W);
		W.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(MappingContext));

		FEnhancedActionKeyMapping& S = MappingContext->MapKey(MoveAction, EKeys::S);
		S.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(MappingContext));
		S.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));

		FEnhancedActionKeyMapping& A = MappingContext->MapKey(MoveAction, EKeys::A);
		A.Modifiers.Add(NewObject<UInputModifierNegate>(MappingContext));

		MappingContext->MapKey(MoveAction, EKeys::D);
	}

	MappingContext->MapKey(LookAction, EKeys::Mouse2D);
	MappingContext->MapKey(JumpAction, EKeys::SpaceBar);
	MappingContext->MapKey(SprintAction, EKeys::LeftShift);
	MappingContext->MapKey(CrouchAction, EKeys::LeftControl);
	MappingContext->MapKey(InteractAction, EKeys::E);

	MappingContext->MapKey(PauseAction, EKeys::Escape);
	MappingContext->MapKey(PauseAction, EKeys::Gamepad_Special_Right);
}

void AOWPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	BuildInputObjects();

	UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
	if (!Enhanced)
	{
		UE_LOG(LogTemp, Error,
			TEXT("AOWPlayerController needs an EnhancedInputComponent; check DefaultInputComponentClass in DefaultInput.ini."));
		return;
	}

	Enhanced->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AOWPlayerController::OnMove);
	Enhanced->BindAction(LookAction, ETriggerEvent::Triggered, this, &AOWPlayerController::OnLook);
	Enhanced->BindAction(JumpAction, ETriggerEvent::Started, this, &AOWPlayerController::OnJumpStarted);
	Enhanced->BindAction(JumpAction, ETriggerEvent::Completed, this, &AOWPlayerController::OnJumpCompleted);
	Enhanced->BindAction(SprintAction, ETriggerEvent::Started, this, &AOWPlayerController::OnSprintStarted);
	Enhanced->BindAction(SprintAction, ETriggerEvent::Completed, this, &AOWPlayerController::OnSprintCompleted);
	Enhanced->BindAction(CrouchAction, ETriggerEvent::Started, this, &AOWPlayerController::OnCrouchStarted);
	Enhanced->BindAction(InteractAction, ETriggerEvent::Started, this, &AOWPlayerController::OnInteractStarted);
	Enhanced->BindAction(PauseAction, ETriggerEvent::Started, this, &AOWPlayerController::OnPauseStarted);
}

void AOWPlayerController::ApplyInputMappingContext()
{
	BuildInputObjects();

	UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (!Subsystem)
	{
		UE_LOG(LogTemp, Error, TEXT("[OWInput] no EnhancedInputLocalPlayerSubsystem"));
		return;
	}

	// AddMappingContext only queues a rebuild of the evaluated mappings.
	FModifyContextOptions Options;
	Options.bForceImmediately = true;
	Options.bIgnoreAllPressedKeysUntilRelease = false;

	Subsystem->ClearAllMappings();
	Subsystem->AddMappingContext(MappingContext, 0, Options);
}

void AOWPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	BuildInputObjects();
	ApplyInputMappingContext();

	// Start on the title screen: the game is paused until the player presses Play.
	OWSettings::ApplyQualityPreset(OWSettings::GetQualityPreset());
	ShowScreen(EScreen::MainMenu);
}

void AOWPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (!IsLocalController())
	{
		return;
	}

	ApplyInputMappingContext();

	if (AOWCharacter* PlayerCharacter = Cast<AOWCharacter>(InPawn))
	{
		PlayerCharacter->SetLookSensitivity(OWSettings::GetMouseSensitivity());
		CreateHud(PlayerCharacter);
	}
}

AOWCharacter* AOWPlayerController::GetOWCharacter() const
{
	return Cast<AOWCharacter>(GetPawn());
}

void AOWPlayerController::OnMove(const FInputActionValue& Value)
{
	if (IsMenuOpen())
	{
		return;
	}

	const FVector2D Axis = Value.Get<FVector2D>();

	// Driving: forward/back is throttle/brake, left/right is steering.
	if (AOWVehicle* Car = Cast<AOWVehicle>(GetPawn()))
	{
		Car->ApplySteering(Axis.X);
		Car->ApplyThrottle(Axis.Y);
		return;
	}

	if (AOWCharacter* Player = GetOWCharacter())
	{
		Player->ApplyMove(Axis);
	}
}

void AOWPlayerController::OnLook(const FInputActionValue& Value)
{
	if (IsMenuOpen())
	{
		return;
	}
	if (AOWCharacter* Player = GetOWCharacter())
	{
		Player->ApplyLook(Value.Get<FVector2D>());
	}
}

void AOWPlayerController::OnJumpStarted(const FInputActionValue& Value)
{
	if (IsMenuOpen())
	{
		return;
	}
	// In a car the same key is the handbrake.
	if (AOWVehicle* Car = Cast<AOWVehicle>(GetPawn()))
	{
		Car->SetHandbrake(true);
		return;
	}
	if (AOWCharacter* Player = GetOWCharacter())
	{
		Player->StartJump();
	}
}

void AOWPlayerController::OnJumpCompleted(const FInputActionValue& Value)
{
	if (AOWVehicle* Car = Cast<AOWVehicle>(GetPawn()))
	{
		Car->SetHandbrake(false);
		return;
	}
	if (AOWCharacter* Player = GetOWCharacter())
	{
		Player->StopJump();
	}
}

void AOWPlayerController::OnSprintStarted(const FInputActionValue& Value)
{
	if (!IsMenuOpen())
	{
		if (AOWCharacter* Player = GetOWCharacter())
		{
			Player->StartSprint();
		}
	}
}

void AOWPlayerController::OnSprintCompleted(const FInputActionValue& Value)
{
	if (AOWCharacter* Player = GetOWCharacter())
	{
		Player->StopSprint();
	}
}

void AOWPlayerController::OnCrouchStarted(const FInputActionValue& Value)
{
	if (!IsMenuOpen())
	{
		if (AOWCharacter* Player = GetOWCharacter())
		{
			Player->ToggleCrouch();
		}
	}
}

void AOWPlayerController::OnInteractStarted(const FInputActionValue& Value)
{
	if (IsMenuOpen())
	{
		return;
	}
	// E in a car climbs out.
	if (AOWVehicle* Car = Cast<AOWVehicle>(GetPawn()))
	{
		Car->ExitVehicle();
		return;
	}
	if (AOWCharacter* Player = GetOWCharacter())
	{
		Player->Interact();
	}
}

void AOWPlayerController::OnPauseStarted(const FInputActionValue& Value)
{
	switch (CurrentScreen)
	{
	case EScreen::Game:
		ShowScreen(EScreen::Pause);
		break;
	case EScreen::Pause:
		ShowScreen(EScreen::Game);
		break;
	case EScreen::Settings:
		ShowScreen(bSettingsFromMainMenu ? EScreen::MainMenu : EScreen::Pause);
		break;
	case EScreen::MainMenu:
	default:
		// The title screen is left through its Play button only.
		break;
	}
}

// ---------------------------------------------------------------- screens

bool AOWPlayerController::IsMenuOpen() const
{
	return CurrentScreen != EScreen::Game;
}

void AOWPlayerController::SkipMenu()
{
	if (CurrentScreen != EScreen::Game)
	{
		ShowScreen(EScreen::Game);
	}
}

void AOWPlayerController::ShowScreen(EScreen Screen, bool bFromMainMenu)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}

	HideScreens();

	CurrentScreen = Screen;
	bSettingsFromMainMenu = bFromMainMenu;

	switch (Screen)
	{
	case EScreen::MainMenu:
	{
		TSharedRef<SOWMainMenu> Menu = SNew(SOWMainMenu)
			.OnPlay(FOWMenuAction::CreateLambda([this]() { ShowScreen(EScreen::Game); }))
			.OnSettings(FOWMenuAction::CreateLambda([this]() { ShowScreen(EScreen::Settings, true); }))
			.OnQuit(FOWMenuAction::CreateLambda([this]()
				{
					UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
				}));
		CurrentScreenWidget = Menu;
		break;
	}
	case EScreen::Pause:
	{
		TSharedRef<SOWPauseMenu> Menu = SNew(SOWPauseMenu)
			.OnResume(FOWMenuAction::CreateLambda([this]() { ShowScreen(EScreen::Game); }))
			.OnSettings(FOWMenuAction::CreateLambda([this]() { ShowScreen(EScreen::Settings, false); }))
			.OnMainMenu(FOWMenuAction::CreateLambda([this]() { ShowScreen(EScreen::MainMenu); }))
			.OnQuit(FOWMenuAction::CreateLambda([this]()
				{
					UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
				}));
		CurrentScreenWidget = Menu;
		break;
	}
	case EScreen::Settings:
	{
		TSharedRef<SOWSettingsPanel> Panel = SNew(SOWSettingsPanel)
			.OnBack(FOWMenuAction::CreateLambda([this]()
				{
					ShowScreen(bSettingsFromMainMenu ? EScreen::MainMenu : EScreen::Pause, bSettingsFromMainMenu);
				}));
		CurrentScreenWidget = Panel;
		break;
	}
	case EScreen::Game:
	default:
		break;
	}

	if (Screen == EScreen::Game)
	{
		UGameplayStatics::SetGamePaused(this, false);
		SetInputMode(FInputModeGameOnly());
		bShowMouseCursor = false;

		if (AOWCharacter* Player = GetOWCharacter())
		{
			Player->SetLookSensitivity(OWSettings::GetMouseSensitivity());
		}
		return;
	}

	GEngine->GameViewport->AddViewportWidgetContent(CurrentScreenWidget.ToSharedRef(), 30);

	// Paused, but the menu is interactive: GameAndUI keeps Escape working so the
	// player can close the menu without reaching for the mouse.
	UGameplayStatics::SetGamePaused(this, true);
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(CurrentScreenWidget);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
}

void AOWPlayerController::HideScreens()
{
	if (CurrentScreenWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(CurrentScreenWidget.ToSharedRef());
	}
	CurrentScreenWidget.Reset();
}

// ---------------------------------------------------------------- hud

void AOWPlayerController::CreateHud(AOWCharacter* PlayerCharacter)
{
	if (Hud.IsValid() || !GEngine || !GEngine->GameViewport)
	{
		return;
	}

	Hud = SNew(SOWPlayerHud)
		.OwnerCharacter(PlayerCharacter)
		.World(GetWorld());
	GEngine->GameViewport->AddViewportWidgetContent(Hud.ToSharedRef(), 10);
}

void AOWPlayerController::RemoveHud()
{
	if (Hud.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(Hud.ToSharedRef());
	}
	Hud.Reset();
}

void AOWPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HideScreens();
	RemoveHud();
	Super::EndPlay(EndPlayReason);
}

#undef LOCTEXT_NAMESPACE
