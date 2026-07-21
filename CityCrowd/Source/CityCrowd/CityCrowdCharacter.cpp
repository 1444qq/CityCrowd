#include "CityCrowdCharacter.h"
#include "InteractionComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/CapsuleComponent.h"

ACityCrowdCharacter::ACityCrowdCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    // 碰撞胶囊体
    GetCapsuleComponent()->InitCapsuleSize(35.0f, 90.0f);

    // 禁用角色旋转跟随相机
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    // 角色移动配置
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
    GetCharacterMovement()->JumpZVelocity = 420.0f;
    GetCharacterMovement()->AirControl = 0.2f;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

    // SpringArm
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 400.0f;
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 3.0f;

    // Camera
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    // Interaction Component
    InteractionComp = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractionComp"));
}

void ACityCrowdCharacter::BeginPlay()
{
    Super::BeginPlay();
}

void ACityCrowdCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void ACityCrowdCharacter::TryInteract()
{
    if (InteractionComp)
    {
        InteractionComp->PerformInteraction();
    }
}
