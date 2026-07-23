#include "CityCrowdPlayerController.h"
#include "CityCrowdCharacter.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "CrowdManager.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"

ACityCrowdPlayerController::ACityCrowdPlayerController()
{
    bShowMouseCursor = false;
    DefaultMouseCursor = EMouseCursor::Crosshairs;
}

void ACityCrowdPlayerController::BeginPlay()
{
    Super::BeginPlay();

    if (UEnhancedInputLocalPlayerSubsystem* Subsystem = 
        ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
    {
        if (DefaultMappingContext)
        {
            Subsystem->AddMappingContext(DefaultMappingContext, 0);
        }
    }

    SetInputMode(FInputModeGameOnly());
}

void ACityCrowdPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
    {
        if (MoveAction)
        {
            EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ACityCrowdPlayerController::OnMove);
        }
        if (LookAction)
        {
            EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ACityCrowdPlayerController::OnLook);
        }
        if (JumpAction)
        {
            EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACityCrowdPlayerController::OnJump);
            EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACityCrowdPlayerController::OnStopJump);
        }
        if (SprintAction)
        {
            EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &ACityCrowdPlayerController::OnSprintStart);
            EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &ACityCrowdPlayerController::OnSprintStop);
        }
        if (InteractAction)
        {
            EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &ACityCrowdPlayerController::OnInteract);
        }
        if (FlyModeAction)
        {
            EnhancedInput->BindAction(FlyModeAction, ETriggerEvent::Started, this,
                &ACityCrowdPlayerController::OnToggleFly);
        }
        if (PauseAction)
        {
            EnhancedInput->BindAction(PauseAction, ETriggerEvent::Started, this, &ACityCrowdPlayerController::OnPause);
        }
    }
}

void ACityCrowdPlayerController::OnMove(const FInputActionValue& Value)
{
    APawn* ControlledPawn = GetPawn();
    if (!ControlledPawn) return;

    FVector2D MovementVector = Value.Get<FVector2D>();

    if (bFlyMode)
    {
        float CurrentSpeed = FlySpeed;
        // Shift加速飞行
        FVector Forward = ControlledPawn->GetActorForwardVector() * MovementVector.Y;
        FVector Right = ControlledPawn->GetActorRightVector() * MovementVector.X;
        FVector Up = FVector::UpVector * 0; // 上下用其他键
        
        ControlledPawn->AddMovementInput(Forward + Right, CurrentSpeed / 100.0f);
    }
    else
    {
        if (ACityCrowdCharacter* Character = Cast<ACityCrowdCharacter>(ControlledPawn))
        {
            const FRotator Rotation = GetControlRotation();
            const FRotator YawRotation(0, Rotation.Yaw, 0);
            const FVector ForwardDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
            const FVector RightDir = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

            Character->AddMovementInput(ForwardDir, MovementVector.Y);
            Character->AddMovementInput(RightDir, MovementVector.X);
        }
    }
}

void ACityCrowdPlayerController::OnLook(const FInputActionValue& Value)
{
    FVector2D LookAxisVector = Value.Get<FVector2D>();
    AddYawInput(LookAxisVector.X * MouseSensitivity);
    AddPitchInput(LookAxisVector.Y * MouseSensitivity);
}

void ACityCrowdPlayerController::OnJump()
{
    if (ACityCrowdCharacter* Character = Cast<ACityCrowdCharacter>(GetPawn()))
    {
        Character->Jump();
    }
}

void ACityCrowdPlayerController::OnStopJump()
{
    if (ACityCrowdCharacter* Character = Cast<ACityCrowdCharacter>(GetPawn()))
    {
        Character->StopJumping();
    }
}

void ACityCrowdPlayerController::OnSprintStart()
{
    if (ACityCrowdCharacter* Character = Cast<ACityCrowdCharacter>(GetPawn()))
    {
        Character->GetCharacterMovement()->MaxWalkSpeed = 600.0f;
    }
}

void ACityCrowdPlayerController::OnSprintStop()
{
    if (ACityCrowdCharacter* Character = Cast<ACityCrowdCharacter>(GetPawn()))
    {
        Character->GetCharacterMovement()->MaxWalkSpeed = 400.0f;
    }
}

void ACityCrowdPlayerController::OnInteract()
{
    // 委托给Character的交互组件
    if (ACityCrowdCharacter* Character = Cast<ACityCrowdCharacter>(GetPawn()))
    {
        Character->TryInteract();
    }
}

void ACityCrowdPlayerController::OnToggleFly(const FInputActionValue& Value)
{
    ToggleFlyMode();
}

void ACityCrowdPlayerController::OnPause()
{
    // 暂停/恢复游戏
    if (IsPaused())
    {
        SetPause(false);
        SetInputMode(FInputModeGameOnly());
        bShowMouseCursor = false;
    }
    else
    {
        SetPause(true);
        SetInputMode(FInputModeGameAndUI());
        bShowMouseCursor = true;
    }
}

void ACityCrowdPlayerController::ToggleFlyMode()
{
    bFlyMode = !bFlyMode;

    if (ACityCrowdCharacter* Character = Cast<ACityCrowdCharacter>(GetPawn()))
    {
        if (bFlyMode)
        {
            Character->GetCharacterMovement()->SetMovementMode(MOVE_Flying);
            Character->GetCharacterMovement()->GravityScale = 0.0f;
        }
        else
        {
            Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            Character->GetCharacterMovement()->GravityScale = 1.0f;
        }
    }

    UE_LOG(LogTemp, Log, TEXT("Fly mode: %s"), bFlyMode ? TEXT("ON") : TEXT("OFF"));
}

FString ACityCrowdPlayerController::GetGameTimeString() const
{
    // 从CrowdManager获取时间
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACrowdManager::StaticClass(), FoundActors);
    if (FoundActors.Num() > 0)
    {
        ACrowdManager* CrowdMgr = Cast<ACrowdManager>(FoundActors[0]);
        if (CrowdMgr)
        {
            float Time = CrowdMgr->GetCurrentGameTime();
            int32 Hours = FMath::FloorToInt(Time);
            int32 Minutes = FMath::FloorToInt((Time - Hours) * 60.0f);
            return FString::Printf(TEXT("%02d:%02d"), Hours, Minutes);
        }
    }
    return TEXT("08:00");
}

int32 ACityCrowdPlayerController::GetActiveNPCCount() const
{
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACrowdManager::StaticClass(), FoundActors);
    if (FoundActors.Num() > 0)
    {
        ACrowdManager* CrowdMgr = Cast<ACrowdManager>(FoundActors[0]);
        if (CrowdMgr)
        {
            return CrowdMgr->GetCrowdStats().ActiveNPCs;
        }
    }
    return 0;
}

int32 ACityCrowdPlayerController::GetActiveVehicleCount() const
{
    TArray<AActor*> FoundActors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ACrowdManager::StaticClass(), FoundActors);
    if (FoundActors.Num() > 0)
    {
        ACrowdManager* CrowdMgr = Cast<ACrowdManager>(FoundActors[0]);
        if (CrowdMgr)
        {
            return CrowdMgr->GetCrowdStats().ActiveVehicles;
        }
    }
    return 0;
}
