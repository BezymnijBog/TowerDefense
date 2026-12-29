// Made by Kurchev Aleksandr; e-mail: kurchev-al@yandex.ru

#include "Actors/UnitPreview.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Utils/BaseUtils.h"

// Sets default values
AUnitPreview::AUnitPreview()
{
    CapsuleCollision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
    SetRootComponent(CapsuleCollision);
    CapsuleCollision->SetCollisionResponseToChannel(Collision::UnitPlacement, ECR_Ignore);

    Mesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
    Mesh->SetupAttachment(CapsuleCollision);
    Mesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);

    StaticMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
    StaticMesh->SetupAttachment(CapsuleCollision);
    StaticMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
}

bool AUnitPreview::HasCollisionIntersections() const
{
    return !OverlappedActors.IsEmpty();
}

USkeletalMeshComponent* AUnitPreview::GetMesh() const
{
    return Mesh;
}

void AUnitPreview::SetPreviewMesh(const AActor& Source)
{
    Mesh->SetSkeletalMesh(nullptr);
    StaticMesh->SetStaticMesh(nullptr);
    const USkeletalMeshComponent* SkeletalSource = Source.FindComponentByClass<USkeletalMeshComponent>();
    if (IsValid(SkeletalSource) && IsValid(SkeletalSource->GetSkeletalMeshAsset()))
    {
        Mesh->SetSkeletalMesh(SkeletalSource->GetSkeletalMeshAsset());
        Mesh->SetRelativeTransform(SkeletalSource->GetRelativeTransform());
    }
    else if (const UStaticMeshComponent* StaticSource = Source.FindComponentByClass<UStaticMeshComponent>(); IsValid(StaticSource))
    {
        StaticMesh->SetStaticMesh(StaticSource->GetStaticMesh());
        StaticMesh->SetRelativeTransform(StaticSource == Source.GetRootComponent() ? FTransform::Identity : StaticSource->GetRelativeTransform());
    }
}

void AUnitPreview::SetPreviewMaterial(UMaterialInterface* Material)
{
    UMeshComponent* ActiveMesh = IsValid(Mesh->GetSkeletalMeshAsset()) ? static_cast<UMeshComponent*>(Mesh.Get()) : StaticMesh.Get();
    for (int32 Index = 0; Index < ActiveMesh->GetNumMaterials(); ++Index)
    {
        ActiveMesh->SetMaterial(Index, Material);
    }
}

// Called when the game starts or when spawned
void AUnitPreview::BeginPlay()
{
    Super::BeginPlay();
    CapsuleCollision->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::OnBeginOverlap);
    CapsuleCollision->OnComponentEndOverlap.AddUniqueDynamic(this, &ThisClass::OnEndOverlap);
}

void AUnitPreview::OnBeginOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int, bool, const FHitResult&)
{
    OverlappedActors.Emplace(OtherActor);
}

void AUnitPreview::OnEndOverlap(UPrimitiveComponent*, AActor* OtherActor, UPrimitiveComponent*, int)
{
    OverlappedActors.Remove(OtherActor);
}
