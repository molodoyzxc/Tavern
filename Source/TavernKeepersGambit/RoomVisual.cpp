#include "RoomVisual.h"

#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/ChildActorComponent.h"
#include "World/RoomType.h"

ARoomVisual::ARoomVisual()
{
    Root = CreateDefaultSubobject<USceneComponent>("Root");
    SetRootComponent(Root);

    FloorMesh = CreateDefaultSubobject<UStaticMeshComponent>("Floor");
    FloorMesh->SetupAttachment(Root);
    WallUp = CreateDefaultSubobject<UStaticMeshComponent>("WallUp");
    WallUp->SetupAttachment(Root);
    WallDown = CreateDefaultSubobject<UStaticMeshComponent>("WallDown");
    WallDown->SetupAttachment(Root);
    WallLeft = CreateDefaultSubobject<UStaticMeshComponent>("WallLeft");
    WallLeft->SetupAttachment(Root);
    WallRight = CreateDefaultSubobject<UStaticMeshComponent>("WallRight");
    WallRight->SetupAttachment(Root);

    DoorBoxUp = CreateDefaultSubobject<UBoxComponent>("DoorUp");
    DoorBoxUp->SetupAttachment(Root);
    DoorBoxDown = CreateDefaultSubobject<UBoxComponent>("DoorDown");
    DoorBoxDown->SetupAttachment(Root);
    DoorBoxLeft = CreateDefaultSubobject<UBoxComponent>("DoorLeft");
    DoorBoxLeft->SetupAttachment(Root);
    DoorBoxRight = CreateDefaultSubobject<UBoxComponent>("DoorRight");
    DoorBoxRight->SetupAttachment(Root);

    auto SetupDoorBox = [&](UBoxComponent* Box)
    {
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionObjectType(ECollisionChannel::ECC_WorldDynamic);
        Box->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
        Box->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
        Box->SetGenerateOverlapEvents(true);
        Box->SetBoxExtent(FVector(40.0f,100.0f,120.0f));
    };

    SetupDoorBox(DoorBoxUp);
    SetupDoorBox(DoorBoxDown);
    SetupDoorBox(DoorBoxLeft);
    SetupDoorBox(DoorBoxRight);

    DoorBoxUp->OnComponentBeginOverlap.AddDynamic(this, &ARoomVisual::HandleDoorOverlap);
    DoorBoxDown->OnComponentBeginOverlap.AddDynamic(this, &ARoomVisual::HandleDoorOverlap);
    DoorBoxLeft->OnComponentBeginOverlap.AddDynamic(this, &ARoomVisual::HandleDoorOverlap);
    DoorBoxRight->OnComponentBeginOverlap.AddDynamic(this, &ARoomVisual::HandleDoorOverlap);

    PlayerSpawn = CreateDefaultSubobject<USceneComponent>("PlayerSpawn");
    PlayerSpawn->SetupAttachment(Root);

    EnemySpawn1 = CreateDefaultSubobject<USceneComponent>("EnemySpawn1");
    EnemySpawn1->SetupAttachment(Root);
    EnemySpawn2 = CreateDefaultSubobject<USceneComponent>("EnemySpawn2");
    EnemySpawn2->SetupAttachment(Root);
    EnemySpawn3 = CreateDefaultSubobject<USceneComponent>("EnemySpawn3");
    EnemySpawn3->SetupAttachment(Root);
    EnemySpawn4 = CreateDefaultSubobject<USceneComponent>("EnemySpawn4");
    EnemySpawn4->SetupAttachment(Root);
    EnemySpawn5 = CreateDefaultSubobject<USceneComponent>("EnemySpawn5");
    EnemySpawn5->SetupAttachment(Root);

    GroupSpawn1 = CreateDefaultSubobject<USceneComponent>("GroupSpawn1");
    GroupSpawn1->SetupAttachment(Root);
    GroupSpawn2 = CreateDefaultSubobject<USceneComponent>("GroupSpawn2");
    GroupSpawn2->SetupAttachment(Root);
    GroupSpawn3 = CreateDefaultSubobject<USceneComponent>("GroupSpawn3");
    GroupSpawn3->SetupAttachment(Root);
    GroupSpawn4 = CreateDefaultSubobject<USceneComponent>("GroupSpawn4");
    GroupSpawn4->SetupAttachment(Root);
    GroupSpawn5 = CreateDefaultSubobject<USceneComponent>("GroupSpawn5");
    GroupSpawn5->SetupAttachment(Root);

    BossSpawn = CreateDefaultSubobject<USceneComponent>("Boss spawn");
    BossSpawn->SetupAttachment(Root);

    ItemSpawn1 = CreateDefaultSubobject<USceneComponent>("ItemSpawn1");
    ItemSpawn1->SetupAttachment(Root);

    DecorChild = CreateDefaultSubobject<UChildActorComponent>("DecorChild");
    DecorChild->SetupAttachment(Root);
    DecorChild->SetRelativeLocation(FVector::ZeroVector);
    DecorChild->SetRelativeRotation(FRotator::ZeroRotator);

    TreasureChestAnchor = CreateDefaultSubobject<USceneComponent>("TreasureChestAnchor");
    TreasureChestAnchor->SetupAttachment(Root);
    TreasureChestAnchor->SetRelativeLocation(FVector::ZeroVector);
    TreasureChestAnchor->SetRelativeRotation(FRotator::ZeroRotator);

    TreasureChestChild = CreateDefaultSubobject<UChildActorComponent>("TreasureChestChild");
    TreasureChestChild->SetupAttachment(TreasureChestAnchor);
    TreasureChestChild->SetRelativeLocation(FVector::ZeroVector);
    TreasureChestChild->SetRelativeRotation(FRotator::ZeroRotator);
    TreasureChestChild->SetChildActorClass(nullptr);
}

void ARoomVisual::SetWall(UStaticMeshComponent* Wall, bool bOpen, EDungeonDirection Dir)
{
    Wall->SetVisibility(!bOpen, true);
}

void ARoomVisual::ApplyDecorVariant(int32 VariantIndex)
{
    if (!DecorChild) return;

    if (DecorVariants.Num() == 0)
    {
        DecorChild->SetChildActorClass(nullptr);
        return;
    }

    const int32 Clamped = FMath::Clamp(VariantIndex, 0 , DecorVariants.Num() - 1);
    const TSubclassOf<AActor> Cls = DecorVariants[Clamped];

    if (DecorChild->GetChildActorClass() != Cls)
    {
        DecorChild->SetChildActorClass(Cls);
    }
}

void ARoomVisual::BuildRoom(const FRoomCell& Cell, int32 DecorVariantIndex)
{
    SetWall(WallUp, Cell.Doors.Has(EDungeonDirection::Up), EDungeonDirection::Up);
    SetWall(WallDown, Cell.Doors.Has(EDungeonDirection::Down), EDungeonDirection::Down);
    SetWall(WallLeft, Cell.Doors.Has(EDungeonDirection::Left), EDungeonDirection::Left);
    SetWall(WallRight, Cell.Doors.Has(EDungeonDirection::Right), EDungeonDirection::Right);

    ApplyDecorVariant(DecorVariantIndex);

    SetTreasureVisual(Cell.RoomType == ERoomType::Item);
}

void ARoomVisual::GetEnemySpawnPoints(TArray<USceneComponent*>& Out) const
{
    Out.Reset();
    Out.Add(EnemySpawn1);
    Out.Add(EnemySpawn2);
    Out.Add(EnemySpawn3);
    Out.Add(EnemySpawn4);
    Out.Add(EnemySpawn5);
}

void ARoomVisual::GetGroupSpawnPoints(TArray<USceneComponent*>& Out) const
{
    Out.Reset();
    Out.Add(GroupSpawn1);
    Out.Add(GroupSpawn2);
    Out.Add(GroupSpawn3);
    Out.Add(GroupSpawn4);
    Out.Add(GroupSpawn5);
    UE_LOG(LogTemp,Warning,TEXT("Group slots =%d"), Out.Num());
}

void ARoomVisual::GetItemSpawnPoints(TArray<USceneComponent*>& Out) const
{
    Out.Reset();
    Out.Add(ItemSpawn1);
}

void ARoomVisual::GetBossSpawnPoint(TArray<USceneComponent*>& Out) const
{
    Out.Reset();
    Out.Add(BossSpawn);
}

void ARoomVisual::SetTreasureVisual(bool bIsTreasureRoom)
{
    if (!TreasureChestChild) return;

    if (!bIsTreasureRoom || !TreasureChestClass)
    {
        TreasureChestChild->SetChildActorClass(nullptr);
        return;
    }

    if (TreasureChestChild->GetChildActorClass() != TreasureChestClass)
    {
        TreasureChestChild->SetChildActorClass(TreasureChestClass);
    }
}

void ARoomVisual::HandleDoorOverlap(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32, bool, const FHitResult&)
{
    if (Overlapped == DoorBoxUp) { OnDoorClicked.Broadcast(EDungeonDirection::Up); }
    else if (Overlapped == DoorBoxDown) { OnDoorClicked.Broadcast(EDungeonDirection::Down); }
    else if (Overlapped == DoorBoxLeft) { OnDoorClicked.Broadcast(EDungeonDirection::Left); }
    else if (Overlapped == DoorBoxRight) { OnDoorClicked.Broadcast(EDungeonDirection::Right); }
}
