// Fill out your copyright notice in the Description page of Project Settings.


#include "CombatManager.h"

#include "DungeonManager.h"
#include "SoundPlayer.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/KismetSystemLibrary.h"

ACombatManager::ACombatManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ACombatManager::ForceFinishCombat(bool bPlayerWon)
{
    FinishCombat(bPlayerWon);
}

void ACombatManager::BeginPlay()
{
    Super::BeginPlay();
    BindInput();

    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        DisableInput(PC);
    }
}

void ACombatManager::BindInput()
{
    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        EnableInput(PC);
        if (InputComponent)
        {
            InputComponent->BindKey(EKeys::One,   IE_Pressed, this, &ACombatManager::OnSelect1);
            InputComponent->BindKey(EKeys::Two,   IE_Pressed, this, &ACombatManager::OnSelect2);
            InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ACombatManager::OnSelect3);
            InputComponent->BindKey(EKeys::Four,  IE_Pressed, this, &ACombatManager::OnSelect4);
            InputComponent->BindKey(EKeys::Five,  IE_Pressed, this, &ACombatManager::OnSelect5);
            InputComponent->BindKey(EKeys::Left,  IE_Pressed, this, &ACombatManager::OnTargetLeft);
            InputComponent->BindKey(EKeys::Right, IE_Pressed, this, &ACombatManager::OnTargetRight);
            InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ACombatManager::OnConfirm);
        }
    }
}

UCombatUnitComponent* ACombatManager::GetUnit(AActor* A) const
{
    return A ? A->FindComponentByClass<UCombatUnitComponent>() : nullptr;
}

int32 ACombatManager::NextUnactedAliveIndex(int32 From, int32 Dir) const
{
    if (Players.Num()==0) return INDEX_NONE;

    int32 idx = From;
    for (int32 k = 0; k < Players.Num(); ++k)
    {
        idx = (idx + Dir + Players.Num()) % Players.Num();
        if (IsAlive(Players[idx]) && (!PlayerActed.IsValidIndex(idx) || !PlayerActed[idx]))
        {
            return idx;
        }
    }
    return INDEX_NONE;
}

void ACombatManager::ProcessEnemyTurnStep()
{
    if (FirstAliveIndex(Players) == INDEX_NONE)
    {
        FinishCombat(false);
        return;
    }
    
    if (FirstAliveIndex(Enemies) == INDEX_NONE)
    {
        FinishCombat(true);
        return;
    }

    while (EnemyTurnCursor < EnemyTurnOrder.Num())
    {
        const int32 EnemyIdx = EnemyTurnOrder[EnemyTurnCursor];
        if (Enemies.IsValidIndex(EnemyIdx) && IsAlive(Enemies[EnemyIdx]))
            break;
        ++EnemyTurnCursor;
    }

    if (EnemyTurnCursor >= EnemyTurnOrder.Num())
    {
        if (FirstAliveIndex(Players) == INDEX_NONE)
        {
            FinishCombat(false);
            return;
        }

        PlayerActed.Init(false, Players.Num());
        PlayersActedCount = 0;

        CurrentPlayerIdx = FirstAliveIndex(Players);
        CurrentEnemyTargetIdx = FirstAliveIndex(Enemies);

        UE_LOG(LogTemp, Log, TEXT("[ENEMY] Turn end -> player turn"));
        State = ECombatState::PlayerTurn_SelectUnit;
        EnterPlayerSelectUnit();
        return;
    }

    const int32 EnemyIdx = EnemyTurnOrder[EnemyTurnCursor];
    AActor* Enemy = Enemies.IsValidIndex(EnemyIdx) ? Enemies[EnemyIdx] : nullptr;
    if (!Enemy || !IsAlive(Enemy))
    {
        ++EnemyTurnCursor;
        ProcessEnemyTurnStep();
        return;
    }

    TArray<int32> LivePlayers;
    for (int32 i = 0; i < Players.Num(); ++i)
        if (IsAlive(Players[i])) LivePlayers.Add(i);

    if (LivePlayers.Num() == 0)
    {
        FinishCombat(false);
        return;
    }

    const int32 Chosen = LivePlayers[FMath::RandRange(0, LivePlayers.Num() - 1)];
    AActor* Tgt = Players[Chosen];

    LungeAttack(Enemy, Tgt, [this, Enemy, Tgt]()
    {
        UCombatUnitComponent* E = GetUnit(Enemy);
        UCombatUnitComponent* D = GetUnit(Tgt);
        if (!E || !D)
        {
            ++EnemyTurnCursor;
            ProcessEnemyTurnStep();
            return;
        }

        const FAttackDamage Damage = E->MakeAttackDamage();
        FAttackDamageResult Result = D->ApplyDamage(Damage);

        if (Result.DealtTotal > 0 && D->Stats.IsAlive())
        {
            PlayHitAnimation(Tgt);
        }

        if (FirstAliveIndex(Players) == INDEX_NONE)
        {
            FinishCombat(false);
            return;
        }
        if (FirstAliveIndex(Enemies) == INDEX_NONE)
        {
            FinishCombat(true);
            return;
        }

        ++EnemyTurnCursor;
        ProcessEnemyTurnStep();
    });
}

static void PlayAnimationOnActor(AActor* Actor, UAnimMontage* Montage, UAnimSequenceBase* Sequence)
{
    if (!Actor) return;

    ACharacter* Character = Cast<ACharacter>(Actor);
    if (!Character) return;

    USkeletalMeshComponent* Mesh = Character->GetMesh();
    if (!Mesh) return;

    if (UAnimInstance* AnimInstance = Mesh->GetAnimInstance())
    {
        if (Montage)
        {
            AnimInstance->Montage_Play(Montage);
            return;
        }
    }

    if (Sequence)
    {
        Mesh->PlayAnimation(Sequence, false);
    }
}

void ACombatManager::PlayAttackAnimation(AActor* Attacker)
{
    if (UCombatUnitComponent* Unit = GetUnit(Attacker))
    {
        PlayAnimationOnActor(Attacker, Unit->AttackMontage, Unit->AttackAnimation);
    }
}

void ACombatManager::PlayIdleAnimation(AActor* Attacker)
{
    if (!Attacker) return;

    ACharacter* Character = Cast<ACharacter>(Attacker);
    if (!Character) return;

    if (UCombatUnitComponent* Unit = GetUnit(Attacker))
    {
        if (Unit->IdleAnimation)
        {
            if (USkeletalMeshComponent* SkeletalMesh = Character->GetMesh())
            {
                SkeletalMesh->PlayAnimation(Unit->IdleAnimation,true);
            }
        }
    }
}

void ACombatManager::PlayHitAnimation(AActor* Actor)
{
    if (UCombatUnitComponent* Unit = GetUnit(Actor))
    {
        PlayAnimationOnActor(Actor, Unit->HitMontage, Unit->HitAnimation);

        float Duration = 0.5f;

        if (Unit->HitAnimation)
        {
            Duration = Unit->HitAnimation->GetPlayLength();
        }
        else if (Unit->HitMontage)
        {
            Duration = Unit->HitMontage->GetPlayLength();
        }

        FTimerHandle T;
        GetWorldTimerManager().SetTimer(
            T,
            [this, Actor]()
            {
                PlayIdleAnimation(Actor);
            },
            Duration,
            false
            );
    }
}

void ACombatManager::PlayDeathAnimation(AActor* Attacker)
{
    if (UCombatUnitComponent* Unit = GetUnit(Attacker))
    {
        PlayAnimationOnActor(Attacker, Unit->DeathMontage, Unit->DeathAnimation);
    }
}

float ACombatManager::GetAttackAnimationDuration(AActor* Attacker)
{
    if (UCombatUnitComponent* Unit = GetUnit(Attacker))
    {
        if (Unit->AttackMontage)
        {
            return FMath::Max(Unit->AttackMontage->GetPlayLength(), 0.1f);
        }

        if (Unit->AttackAnimation)
        {
            return FMath::Max(Unit->AttackAnimation->GetPlayLength(), 0.1f);
        }
    }

    return 0.25f;
}

bool ACombatManager::IsAlive(const AActor* A) const
{
    if (!A) return false;
    if (const UCombatUnitComponent* C = A->FindComponentByClass<UCombatUnitComponent>())
        return C->Stats.Hp > 0;
    return false;
}

int32 ACombatManager::FirstAliveIndex(const TArray<AActor*>& Arr) const
{
    for (int32 i=0;i<Arr.Num();++i) if (IsAlive(Arr[i])) return i;
    return INDEX_NONE;
}

int32 ACombatManager::NextAliveIndex(const TArray<AActor*>& Arr, int32 From, int32 Dir) const
{
    if (Arr.Num()==0) return INDEX_NONE;
    int32 idx = From;
    for (int32 k=0;k<Arr.Num();++k)
    {
        idx = (idx + Dir + Arr.Num()) % Arr.Num();
        if (IsAlive(Arr[idx])) return idx;
    }
    return INDEX_NONE;
}

void ACombatManager::InitCombat(const TArray<AActor*>& PlayerUnits, const TArray<AActor*>& EnemyUnits)
{
    Players = PlayerUnits; Enemies = EnemyUnits;
    for (AActor* A: Players) if (UCombatUnitComponent* C=GetUnit(A)) C->OnDied.AddUniqueDynamic(this, &ACombatManager::OnUnitDied);
    for (AActor* A: Enemies) if (UCombatUnitComponent* C=GetUnit(A)) C->OnDied.AddUniqueDynamic(this, &ACombatManager::OnUnitDied);


    PlayerActed.Init(false, Players.Num());
    PlayersActedCount = 0;
    State = ECombatState::PlayerTurn_SelectUnit;
    CurrentPlayerIdx = FirstAliveIndex(Players);
    CurrentEnemyTargetIdx = FirstAliveIndex(Enemies);
    EnterPlayerSelectUnit();
}

void ACombatManager::EnterPlayerSelectUnit()
{
    State = ECombatState::PlayerTurn_SelectUnit;
    if (CurrentPlayerIdx == INDEX_NONE)
    {
        UE_LOG(LogTemp,Log,TEXT("[TURN] No current -> enemy turn"));
        ResolveEnemyTurn();
        return;
    }
    
    if (!IsAlive(Players[CurrentPlayerIdx]) || (PlayerActed.IsValidIndex(CurrentPlayerIdx) && PlayerActed[CurrentPlayerIdx]) )
    {
        CurrentPlayerIdx = NextUnactedAliveIndex(CurrentPlayerIdx, +1);
        if (CurrentPlayerIdx == INDEX_NONE)
        {
            UE_LOG(LogTemp,Log,TEXT("[TURN] All acted -> enemy turn"));
            ResolveEnemyTurn();
            return;
        }
    }
    UE_LOG(LogTemp,Log,TEXT("[TURN] Select unit idx = %d"),CurrentPlayerIdx);
}

void ACombatManager::EnterPlayerSelectTarget()
{
    State = ECombatState::PlayerTurn_SelectTarget;
    if (CurrentEnemyTargetIdx == INDEX_NONE) CurrentEnemyTargetIdx = FirstAliveIndex(Enemies);
}

void ACombatManager::OnSelect1()
{
    if (bInputLocked || State != ECombatState::PlayerTurn_SelectUnit) return;
    if (Players.Num()>0 && IsAlive(Players[0]) && (!PlayerActed.IsValidIndex(0) || !PlayerActed[0]))
    {
        CurrentPlayerIdx=0; EnterPlayerSelectTarget();
    }
}

void ACombatManager::OnSelect2()
{
    if (bInputLocked || State != ECombatState::PlayerTurn_SelectUnit) return;
    if (Players.Num()>1 && IsAlive(Players[1]) && (!PlayerActed.IsValidIndex(1) || !PlayerActed[1]))
    {
        CurrentPlayerIdx=1; EnterPlayerSelectTarget();
    }
}

void ACombatManager::OnSelect3()
{
    if (bInputLocked || State != ECombatState::PlayerTurn_SelectUnit) return;
    if (Players.Num()>2 && IsAlive(Players[2]) && (!PlayerActed.IsValidIndex(2) || !PlayerActed[2]))
    {
        CurrentPlayerIdx=2; EnterPlayerSelectTarget();
    }
}

void ACombatManager::OnSelect4()
{
    if (bInputLocked || State != ECombatState::PlayerTurn_SelectUnit) return;
    if (Players.Num()>3 && IsAlive(Players[3]) && (!PlayerActed.IsValidIndex(3) || !PlayerActed[3]))
    {
        CurrentPlayerIdx=3; EnterPlayerSelectTarget();
    }
}

void ACombatManager::OnSelect5()
{
    if (bInputLocked || State != ECombatState::PlayerTurn_SelectUnit) return;
    if (Players.Num()>4 && IsAlive(Players[4]) && (!PlayerActed.IsValidIndex(4) || !PlayerActed[4]))
    {
        CurrentPlayerIdx=4; EnterPlayerSelectTarget();
    }
}

void ACombatManager::OnTargetLeft()
{
    if (bInputLocked || State != ECombatState::PlayerTurn_SelectTarget) return;
    CurrentEnemyTargetIdx = NextAliveIndex(Enemies, CurrentEnemyTargetIdx, -1);

    if (SelectedTarget)
    {
        SyncSelectionPointersAndBroadcast();
    }
}

void ACombatManager::OnTargetRight()
{
    if (bInputLocked || State != ECombatState::PlayerTurn_SelectTarget) return;
    CurrentEnemyTargetIdx = NextAliveIndex(Enemies, CurrentEnemyTargetIdx, +1);

    if (SelectedTarget)
    {
        SyncSelectionPointersAndBroadcast();
    }
}

void ACombatManager::OnConfirm()
{
    if (bInputLocked) return;
    if (State == ECombatState::PlayerTurn_SelectTarget)
    {
        ResolvePlayerAttack();
    }
}

void ACombatManager::OnUnitDied(AActor* Unit)
{
    if (!Unit) return;

    if (Unit == SelectedAttacker)
    {
        SelectedAttacker = nullptr;
        OnAttackerChanged.Broadcast(nullptr);
    }

    if (Unit == SelectedTarget)
    {
        SelectedTarget = nullptr;
        OnTargetChanged.Broadcast(nullptr);
    }

    PlayDeathAnimation(Unit);
    
    Unit->SetActorEnableCollision(false);
    
    if (Enemies.Contains(Unit))
    {
        if (FirstAliveIndex(Enemies) == INDEX_NONE)
        {
            FinishCombat(true);
            return;
        }

        if (CurrentEnemyTargetIdx!=INDEX_NONE && !IsAlive(Enemies[CurrentEnemyTargetIdx]))
        {
            CurrentEnemyTargetIdx = FirstAliveIndex(Enemies);
        }
    }

    if (Players.Contains(Unit))
    {
        int32 idx = Players.IndexOfByKey(Unit);
        if (idx != INDEX_NONE && PlayerActed.IsValidIndex(idx) && !PlayerActed[idx])
        {
            PlayerActed[idx] = true;
            ++PlayersActedCount;
        }
        if (FirstAliveIndex(Players) == INDEX_NONE)
        {
            FinishCombat(false);
            return;
        }
        if (CurrentPlayerIdx == idx)
        {
            CurrentPlayerIdx = NextUnactedAliveIndex(CurrentPlayerIdx,+1);
        }
    }
}

void ACombatManager::LungeAttack(AActor* Attacker, AActor* Target, TFunction<void()> Callback)
{
    if (!Attacker || !Target)
    {
        if (Callback) Callback();
        return;
    }

    UCombatUnitComponent* Unit = GetUnit(Attacker);
    const bool bIsMelee = !Unit || Unit->AttackRange == EAttackRange::Melee;

    USoundPlayer::Play2D(this,SFX_Attack);
    
    PlayAttackAnimation(Attacker);

    USceneComponent* Comp = Attacker->GetRootComponent();
    if (!Comp)
    {
        if (Callback) Callback();
        return;
    }

    bInputLocked = true;

    const FVector FromWorld = Comp->GetComponentLocation();
    const FVector TargetWorld = Target->GetActorLocation();

    const float AttackDuration = GetAttackAnimationDuration(Attacker);

    if (!bIsMelee)
    {
        FTimerHandle T;
        GetWorldTimerManager().SetTimer(
            T,
            [this, Callback]()
            {
                bInputLocked = false;
                if (Callback) Callback();
            },
            AttackDuration,
            false
        );
        return;
    }

    // БЛИЖНИЙ БОЙ
    float AttackDistance = 120.f;
    if (ACharacter* TargetChar = Cast<ACharacter>(Target))
    {
        if (UCapsuleComponent* Capsule = TargetChar->GetCapsuleComponent())
        {
            AttackDistance += Capsule->GetScaledCapsuleRadius();
        }
    }
    if (ACharacter* AttChar = Cast<ACharacter>(Attacker))
    {
        if (UCapsuleComponent* Capsule = AttChar->GetCapsuleComponent())
        {
            AttackDistance += Capsule->GetScaledCapsuleRadius();
        }
    }

    const float SignY = (FromWorld.Y < TargetWorld.Y) ? 1.f : -1.f;

    FVector ToWorld;
    ToWorld.X = TargetWorld.X;
    ToWorld.Y = TargetWorld.Y - SignY * AttackDistance;
    ToWorld.Z = FromWorld.Z;

    const USceneComponent* Parent = Comp->GetAttachParent();
    const FTransform ParentTM = Parent ? Parent->GetComponentTransform() : FTransform::Identity;

    const FVector FromRel = ParentTM.InverseTransformPosition(FromWorld);
    const FVector ToRel   = ParentTM.InverseTransformPosition(ToWorld);

    Comp->SetRelativeLocation(ToRel);

    FTimerHandle T;
    GetWorldTimerManager().SetTimer(
        T,
        [this, Comp, FromRel, Attacker, Callback]()
        {
            Comp->SetRelativeLocation(FromRel);
            bInputLocked = false;
            PlayIdleAnimation(Attacker);
            if (Callback) Callback();
        },
        AttackDuration,
        false
    );
}


void ACombatManager::ResolvePlayerAttack()
{
    if (CurrentPlayerIdx==INDEX_NONE || CurrentEnemyTargetIdx==INDEX_NONE)
    {
        ResolveEnemyTurn();
        return;
    }
    
    AActor* Att = Players[CurrentPlayerIdx];
    AActor* Tgt = Enemies[CurrentEnemyTargetIdx];
    
    UCombatUnitComponent* A = GetUnit(Att);
    UCombatUnitComponent* D = GetUnit(Tgt);
    
    if (!A || !D || !A->Stats.IsAlive() || !D->Stats.IsAlive())
    {
        EnterPlayerSelectUnit();
        return;
    }

    const int32 AttackerIdx = CurrentPlayerIdx;
    
    LungeAttack(Att, Tgt, [this, A, D, AttackerIdx, Att, Tgt]()
    {
        auto CallBeforeAttack = [&](AActor* Attacker, AActor* Target)
        {
            if (UInventoryComponent* Inventory = Attacker->FindComponentByClass<UInventoryComponent>())
            {
                FItemEffectContext Context;
                Context.Combat = this;
                Context.OwnerUnit = Attacker;
                Context.TargetUnit = Target;

                for (UItemInstance* Item: Inventory->Items)
                {
                    if (Item && Item->Definition && Item->Definition->Type==EItemType::Passive && Item->Logic)
                    {
                        Item->Logic->OnBeforeAttack(Context);
                    }
                }
            }
        };

        auto CallOnHit = [&](AActor* Attacker, AActor* Target)
        {
            if (UInventoryComponent* Inventory = Attacker->FindComponentByClass<UInventoryComponent>())
            {
                FItemEffectContext Context;
                Context.Combat = this;
                Context.OwnerUnit = Attacker;
                Context.TargetUnit = Target;
                for (UItemInstance* Item: Inventory->Items)
                {
                    if (Item && Item->Definition && Item->Definition->Type==EItemType::Passive && Item->Logic)
                    {
                        Item->Logic->OnHit(Context);
                    }
                }
            }
        };

        CallBeforeAttack(Att, Tgt);
        const FAttackDamage Damage = A->MakeAttackDamage();
        FAttackDamageResult Result = D->ApplyDamage(Damage);
        CallOnHit(Att, Tgt);

        if (Result.DealtTotal > 0 && D->Stats.IsAlive())
        {
            PlayHitAnimation(Tgt);
        }
        
        if (FirstAliveIndex(Enemies) == INDEX_NONE)
        {
            FinishCombat(true);
            return;
        }

        // помечаем юнита
        if (PlayerActed.IsValidIndex(AttackerIdx) && !PlayerActed[AttackerIdx])
        {
            PlayerActed[AttackerIdx] = true;
            ++PlayersActedCount;
        }

        // все походили ход врагов
        if (AllPlayersActed())
        {
            ResolveEnemyTurn();
            return;
        }

        // выбор следующего живого
        int32 next = NextUnactedAliveIndex(AttackerIdx, +1);
        if (next == INDEX_NONE)
        {
            ResolveEnemyTurn();
        }
        else
        {
            CurrentPlayerIdx = next;
            EnterPlayerSelectUnit();
        }
    });
    UE_LOG(LogTemp, Log, TEXT("[TURN] Acted %d/%d"), PlayersActedCount, Players.Num());
}

void ACombatManager::ResolveEnemyTurn()
{
    State = ECombatState::EnemyTurn;
    UE_LOG(LogTemp, Log, TEXT("[ENEMY] Turn start"));

    if (FirstAliveIndex(Players) == INDEX_NONE)
    {
        FinishCombat(false);
        return;
    }

    EnemyTurnOrder.Reset();
    for (int32 i = 0; i < Enemies.Num(); ++i)
    {
        if (IsAlive(Enemies[i]))
        {
            EnemyTurnOrder.Add(i);
        }
    }

    if (EnemyTurnOrder.Num() == 0)
    {
        FinishCombat(true);
        return;
    }

    EnemyTurnCursor = 0;
    ProcessEnemyTurnStep();
}

void ACombatManager::FinishCombat(bool bPlayerWon)
{
    State = bPlayerWon ? ECombatState::Victory : ECombatState::Defeat;

    if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
    {
        DisableInput(PC);
    }
    
    OnCombatFinished.Broadcast(bPlayerWon);
    SetActorTickEnabled(false);
}

void ACombatManager::SyncSelectionPointersAndBroadcast()
{
    AActor* NewAttacker = nullptr;
    AActor* NewTarget = nullptr;

    if (Players.IsValidIndex(CurrentPlayerIdx)) NewAttacker = Players[CurrentPlayerIdx];
    if (Enemies.IsValidIndex(CurrentEnemyTargetIdx)) NewTarget = Enemies[CurrentEnemyTargetIdx];

    if (SelectedAttacker != NewAttacker)
    {
        SelectedAttacker = NewAttacker;
        OnAttackerChanged.Broadcast(SelectedAttacker);
    }

    if (SelectedTarget != NewTarget)
    {
        SelectedTarget = NewTarget;
        OnTargetChanged.Broadcast(SelectedTarget);
    }

    if (OwningDungeon && NewAttacker)
    {
        OwningDungeon->SetSelectedActor(NewAttacker);
    }
}

void ACombatManager::ClearMouseSelections()
{
    if (SelectedAttacker)
    {
        SelectedAttacker = nullptr;
        OnAttackerChanged.Broadcast(nullptr);
    }

    if (SelectedTarget)
    {
        SelectedTarget = nullptr;
        OnTargetChanged.Broadcast(nullptr);
    }

    OnSelectionsCleared.Broadcast();

    if (!bInputLocked && State == ECombatState::PlayerTurn_SelectTarget)
    {
        State = ECombatState::PlayerTurn_SelectUnit;
        EnterPlayerSelectUnit();
    }
}

void ACombatManager::HandleRightClickSelection(AActor* ClickedActor)
{
    if (bInputLocked) return;

    if (State != ECombatState::PlayerTurn_SelectUnit &&
        State != ECombatState::PlayerTurn_SelectTarget)
        return;

    if (!ClickedActor) return;

    UCombatUnitComponent* CU = GetUnit(ClickedActor);
    if (!CU || !CU->Stats.IsAlive()) return;

    const int32 PlayerIdx = Players.IndexOfByKey(ClickedActor);
    const int32 EnemyIdx  = Enemies.IndexOfByKey(ClickedActor);

    if (PlayerIdx != INDEX_NONE)
    {
        if (PlayerActed.IsValidIndex(PlayerIdx) && PlayerActed[PlayerIdx])
            return;

        CurrentPlayerIdx = PlayerIdx;

        if (State == ECombatState::PlayerTurn_SelectUnit)
        {
            EnterPlayerSelectTarget();
        }
    }
    else if (EnemyIdx != INDEX_NONE)
    {
        if (State != ECombatState::PlayerTurn_SelectTarget)
            return;

        CurrentEnemyTargetIdx = EnemyIdx;
    }
    else
    {
        return;
    }

    SyncSelectionPointersAndBroadcast();
}

