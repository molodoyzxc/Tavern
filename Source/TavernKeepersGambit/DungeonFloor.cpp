#include "DungeonFloor.h"

static FORCEINLINE int32 DoorIndex(EDungeonDirection D){ return (int32)D; }

void UDungeonFloor::ResetGrid()
{
    Visited.Reset();
    for (int32 x=0;x<GridSize;++x)
    for (int32 y=0;y<GridSize;++y)
    {
        Cells[x][y].RoomType = ERoomType::Empty;
        Cells[x][y].Doors.Set(EDungeonDirection::Up,false);
        Cells[x][y].Doors.Set(EDungeonDirection::Down,false);
        Cells[x][y].Doors.Set(EDungeonDirection::Left,false);
        Cells[x][y].Doors.Set(EDungeonDirection::Right,false);

        States[x][y] = FRoomRuntimeState{};
    }
}

TArray<FIntPoint> UDungeonFloor::GetNeighbors(const FIntPoint& P) const
{
    TArray<FIntPoint> Res;
    if (P.X>0) Res.Add(FIntPoint(P.X-1,P.Y));
    if (P.X<GridSize-1) Res.Add(FIntPoint(P.X+1,P.Y));
    if (P.Y<GridSize-1) Res.Add(FIntPoint(P.X,P.Y+1));
    if (P.Y>0) Res.Add(FIntPoint(P.X,P.Y-1));
    return Res;
}

int32 UDungeonFloor::CountVisitedNeighbors(const FIntPoint& P) const
{
    int32 Cnt=0;
    for (const auto& N: GetNeighbors(P))
    {
        if (Visited.Contains(N)) ++Cnt;
    }
    return Cnt;
}

void UDungeonFloor::OpenDoorsBetween(const FIntPoint& A, const FIntPoint& B)
{
    const int32 dx = B.X - A.X;
    const int32 dy = B.Y - A.Y;
    if (dx==1 && dy==0)
    {
        Cells[A.X][A.Y].Doors.Set(EDungeonDirection::Right,true);
        Cells[B.X][B.Y].Doors.Set(EDungeonDirection::Left,true);
    }
    else if (dx==-1 && dy==0)
    {
        Cells[A.X][A.Y].Doors.Set(EDungeonDirection::Left,true);
        Cells[B.X][B.Y].Doors.Set(EDungeonDirection::Right,true);
    }
    else if (dx==0 && dy==1)
    {
        Cells[A.X][A.Y].Doors.Set(EDungeonDirection::Down,true);
        Cells[B.X][B.Y].Doors.Set(EDungeonDirection::Up,true);
    }
    else if (dx==0 && dy==-1)
    {
        Cells[A.X][A.Y].Doors.Set(EDungeonDirection::Up,true);
        Cells[B.X][B.Y].Doors.Set(EDungeonDirection::Down,true);
    }

    if (Cells[A.X][A.Y].RoomType == ERoomType::Empty) Cells[A.X][A.Y].RoomType = ERoomType::Normal;
    if (Cells[B.X][B.Y].RoomType == ERoomType::Empty) Cells[B.X][B.Y].RoomType = ERoomType::Normal;
}

EDungeonDirection UDungeonFloor::DirectionTo(const FIntPoint& From, const FIntPoint& To)
{
    const int32 dx = To.X-From.X;
    const int32 dy = To.Y-From.Y;
    if (dx==1 && dy==0) return EDungeonDirection::Right;
    if (dx==-1 && dy==0) return EDungeonDirection::Left;
    if (dx==0 && dy==1) return EDungeonDirection::Down;
    if (dx==0 && dy==-1) return EDungeonDirection::Up;
    return EDungeonDirection::Up;
}

bool UDungeonFloor::CanMove(const FIntPoint& From, const FIntPoint& To) const
{
    if (!IsInside(To)) return false;
    const EDungeonDirection D = DirectionTo(From,To);
    return Cells[From.X][From.Y].Doors.Has(D);
}

FIntPoint UDungeonFloor::Farthest(const FIntPoint& StartP) const
{
    TArray<int32> Dist; Dist.SetNumZeroed(GridSize*GridSize);
    for (int32& v: Dist) v = -1;

    TQueue<FIntPoint> Q;
    Q.Enqueue(StartP);
    Dist[StartP.X*GridSize + StartP.Y] = 0;

    FIntPoint FarthestP = StartP;
    int32 MaxD = 0;

    while (!Q.IsEmpty())
    {
        FIntPoint Cur;
        Q.Dequeue(Cur);
        const int32 D = Dist[Cur.X*GridSize + Cur.Y];

        for (const auto& N: GetNeighbors(Cur))
        {
            const EDungeonDirection Dir = DirectionTo(Cur,N);
            if (Cells[Cur.X][Cur.Y].Doors.Has(Dir) && Dist[N.X*GridSize + N.Y] == -1)
            {
                Dist[N.X*GridSize + N.Y] = D+1;
                Q.Enqueue(N);
                if (D+1 > MaxD)
                {
                    MaxD = D+1;
                    FarthestP = N;
                }
            }
        }
    }
    return FarthestP;
}

TArray<FIntPoint> UDungeonFloor::DeadEndsExcept(const FIntPoint& Exclude) const
{
    TArray<FIntPoint> Ends;
    for (const auto& P: Visited)
    {
        if (P == Exclude) continue;
        int32 Open=0;
        if (Cells[P.X][P.Y].Doors.Has(EDungeonDirection::Up))    ++Open;
        if (Cells[P.X][P.Y].Doors.Has(EDungeonDirection::Down))  ++Open;
        if (Cells[P.X][P.Y].Doors.Has(EDungeonDirection::Left))  ++Open;
        if (Cells[P.X][P.Y].Doors.Has(EDungeonDirection::Right)) ++Open;
        if (Open==1) Ends.Add(P);
    }
    return Ends;
}

void UDungeonFloor::AssignTypesIsaacStyle(const TArray<FIntPoint>& DeadEnds, FRandomStream& Rng)
{
    for (int32 x=0;x<GridSize;++x)
    for (int32 y=0;y<GridSize;++y)
        Cells[x][y].RoomType = ERoomType::Empty;

    for (const auto& P: Visited)
        Cells[P.X][P.Y].RoomType = ERoomType::Enemy;

    Cells[Start.X][Start.Y].RoomType = ERoomType::Start;
    Cells[Boss.X][Boss.Y].RoomType = ERoomType::Boss;

    TArray<FIntPoint> Candidates = DeadEnds;
    Candidates.Remove(Boss);

    auto Degree = [&](const FIntPoint& P)
    {
        int32 D=0;
        if (Cells[P.X][P.Y].Doors.Has(EDungeonDirection::Up))    ++D;
        if (Cells[P.X][P.Y].Doors.Has(EDungeonDirection::Down))  ++D;
        if (Cells[P.X][P.Y].Doors.Has(EDungeonDirection::Left))  ++D;
        if (Cells[P.X][P.Y].Doors.Has(EDungeonDirection::Right)) ++D;
        return D;
    };

    if (Candidates.Num()<2)
    {
        for (const auto& P: Visited)
        {
            if (Candidates.Num()>=2) break;
            if (P==Start || P==Boss) continue;
            const int32 Deg = Degree(P);
            if (Deg==1) continue;
            if (Deg==2) Candidates.Add(P);
        }
    }

    Candidates.StableSort([&](const FIntPoint& A, const FIntPoint& B){ return Rng.RandRange(0,1)==0; });
    const int32 Treasures = FMath::Min(2, Candidates.Num());
    for (int32 i=0;i<Treasures;++i)
        Cells[Candidates[i].X][Candidates[i].Y].RoomType = ERoomType::Item;

    for (const auto& P: Visited)
    {
        if (Cells[P.X][P.Y].RoomType == ERoomType::Enemy)
        {
            if (Rng.RandRange(0,99) < 15) Cells[P.X][P.Y].RoomType = ERoomType::Normal;
        }
    }
}

void UDungeonFloor::BFSBuild(const FIntPoint& StartP, int32 TargetRooms, FRandomStream& Rng)
{
    TQueue<FIntPoint> Q;
    Q.Enqueue(StartP);
    Visited.Add(StartP);
    Cells[StartP.X][StartP.Y].RoomType = ERoomType::Start;

    while (!Q.IsEmpty() && Visited.Num() < TargetRooms)
    {
        FIntPoint Cur; Q.Dequeue(Cur);

        TArray<FIntPoint> Neigh = GetNeighbors(Cur);
        for (int32 i=0;i<Neigh.Num();++i)
        {
            const int32 j = Rng.RandRange(i, Neigh.Num()-1);
            Neigh.Swap(i,j);
        }

        const int32 Need = TargetRooms - Visited.Num();
        const int32 OpenChance = FMath::Min(95, 50 + (Need*45)/FMath::Max(1, TargetRooms));

        bool bAdded = false;
        for (const auto& N: Neigh)
        {
            if (Visited.Num() >= TargetRooms) break;
            if (Visited.Contains(N)) continue;
            if (CountVisitedNeighbors(N) > 1) continue;
            if (!(Rng.RandRange(0,99) < OpenChance)) continue;

            OpenDoorsBetween(Cur,N);
            Visited.Add(N);
            Q.Enqueue(N);
            bAdded = true;
        }

        if (!bAdded && Visited.Num() < TargetRooms)
        {
            for (const auto& N: Neigh)
            {
                if (Visited.Contains(N)) continue;
                if (CountVisitedNeighbors(N) > 1) continue;
                OpenDoorsBetween(Cur,N);
                Visited.Add(N);
                Q.Enqueue(N);
                break;
            }
        }

        if (!Q.IsEmpty() && TargetRooms > 16 && Rng.RandRange(0,99) < 50)
            Q.Enqueue(StartP);

        if (Q.IsEmpty() && Visited.Num() < TargetRooms)
        {
            TArray<FIntPoint> Cands;
            for (const auto& P: Visited)
            {
                for (const auto& N: GetNeighbors(P))
                {
                    if (!Visited.Contains(N) && CountVisitedNeighbors(N) <= 1)
                    {
                        Cands.Add(P);
                        break;
                    }
                }
            }
            if (Cands.Num() > 0)
            {
                const int32 Idx = Rng.RandRange(0, Cands.Num()-1);
                Q.Enqueue(Cands[Idx]);
            }
        }
    }
}

void UDungeonFloor::GenerateRandom(int32 LevelIndex, FRandomStream& Rng)
{
    ResetGrid();

    Start = FIntPoint
    (
        Rng.RandRange(GridSize/3, GridSize - GridSize/3 - 1),
        Rng.RandRange(GridSize/3, GridSize - GridSize/3 - 1)
    );
    Cells[Start.X][Start.Y].RoomType = ERoomType::Start;

    const int32 Target = TargetRoomsForLevel(LevelIndex, Rng);
    BFSBuild(Start, Target, Rng);

    while (Visited.Num() < MinRoomsForLevel(LevelIndex))
    {
        bool bGrown=false;
        for (int32 idx=Visited.Num()-1; idx>=0 && !bGrown; --idx)
        {
            const FIntPoint Cur = Visited[idx];
            for (const auto& N: GetNeighbors(Cur))
            {
                if (Visited.Contains(N)) continue;
                if (CountVisitedNeighbors(N) > 1) continue;
                OpenDoorsBetween(Cur,N);
                Visited.Add(N);
                bGrown = true;
                break;
            }
        }
        if (!bGrown) break;
    }

    Boss = Farthest(Start);
    const TArray<FIntPoint> Ends = DeadEndsExcept(Start);
    AssignTypesIsaacStyle(Ends, Rng);

    Cursor = Start;
}

void UDungeonFloor::GenerateTutorial()
{
    ResetGrid();

    Start = FIntPoint(5,5);
    const FIntPoint EnemyP(4,4);
    const FIntPoint BossP(4,3);
    const FIntPoint ItemP(4,5);

    Cells[Start.X][Start.Y].RoomType = ERoomType::Start;
    Cells[EnemyP.X][EnemyP.Y].RoomType = ERoomType::Enemy;
    Cells[BossP.X][BossP.Y].RoomType = ERoomType::Boss;
    Cells[ItemP.X][ItemP.Y].RoomType = ERoomType::Item;
    
    OpenDoorsBetween(Start, ItemP);
    OpenDoorsBetween(ItemP, EnemyP);
    OpenDoorsBetween(EnemyP, BossP);

    Visited = {Start, EnemyP, ItemP, BossP, };
    Cursor = Start;
}
