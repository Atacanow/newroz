#pragma once

#include "CoreMinimal.h"
#include "SurPlan.generated.h"

/** Measures of the walls in metres, the web version's. Whatever stands on or against the walls reads them here. */
namespace SurWall
{
	inline constexpr double Height = 12.0;
	inline constexpr double Thickness = 3.2;
	/** A merlon every MerlonStep along the outer edge, MerlonHeight above the parapet. */
	inline constexpr double MerlonStep = 2.3;
	inline constexpr double MerlonHeight = 1.05;
	/** Solid course under the merlons along the outer edge of the wall walk. */
	inline constexpr double ParapetHeight = 1.0;
	/** Depth of the parapet and of every merlon, the towers' too. */
	inline constexpr double ParapetThickness = 0.75;
	/** The parapet's centre line runs this far inside the wall's outer face. */
	inline constexpr double ParapetInset = 0.35;

	inline constexpr double CornerTowerRadius = 6.0;
	inline constexpr double CornerTowerHeight = 15.0;
	inline constexpr double MajorTowerRadius = 9.5;
	inline constexpr double MajorTowerHeight = 19.0;
	/** The merlons on a tower are centred this far inside its rim. */
	inline constexpr double TowerMerlonInset = 0.3;
	/** The splayed foot is this many times the tower's radius. */
	inline constexpr double TowerFootScale = 1.2;
	/** Stretches longer than MidTowerSpacing get evenly spaced smaller towers, set MidTowerOffset outside the wall line. */
	inline constexpr double MidTowerSpacing = 30.0;
	inline constexpr double MidTowerRadius = 4.4;
	inline constexpr double MidTowerHeight = 14.0;
	inline constexpr double MidTowerOffset = 1.8;

	/** The gatehouse block is GatePier wider than the plan's gate width on each side and GatehouseHeight tall. */
	inline constexpr double GatePier = 3.0;
	inline constexpr double GatehouseHeight = 15.0;
	/** How much deeper than the wall the gatehouse block is, both faces together. */
	inline constexpr double GatehouseExtraDepth = 1.6;
	inline constexpr double GateArchWidth = 6.2;
	inline constexpr double GateArchHeight = 8.2;
	/** A tower flanks the gatehouse on each side, its centre GateTowerGap beyond the block. */
	inline constexpr double GateTowerRadius = 5.0;
	inline constexpr double GateTowerHeight = 16.5;
	inline constexpr double GateTowerGap = 1.5;
	/** A bastion bites no more than this into the gatehouse. */
	inline constexpr double GateBastionBite = 0.6;
	/** The small doors beside the arch of a three-passage gate, and the solid stone between arch and door. */
	inline constexpr double SideDoorWidth = 2.2;
	inline constexpr double SideDoorPier = 1.3;

	inline constexpr double CitadelHeight = 8.0;
	inline constexpr double CitadelThickness = 2.6;
}

/** An avenue on the plan, in metres. */
USTRUCT(BlueprintType)
struct NEWROZ_API FSurRoad
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	FVector2D From = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	FVector2D To = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double Width = 8.0;
};

/** How one of the main gates is built. The defaults are the plain gate: one arch between two towers. */
USTRUCT(BlueprintType)
struct NEWROZ_API FSurGate
{
	GENERATED_BODY()

	/** 1, or 3 for a large arch with a small square-headed door on each side of it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	int32 Passages = 1;

	/** Width of the gatehouse block along the wall; 0 takes the plan's gate width and its piers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double BlockWidth = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double Height = SurWall::GatehouseHeight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double ArchWidth = SurWall::GateArchWidth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double ArchHeight = SurWall::GateArchHeight;

	/** The round bastion on each side of the gatehouse. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double BastionRadius = SurWall::GateTowerRadius;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double BastionHeight = SurWall::GateTowerHeight;

	/** How far the bastions stand out from the wall line, towards the country. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double BastionOffset = 0.0;

	/** Half columns carrying an arch moulding around the portal, on the outer face. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	bool bPilasters = false;

	/** Framed stone panels beside the portal on the outer face, where the real gate carries its animal reliefs. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	bool bReliefs = false;

	/** Compass direction on the plan (X east, Y south) of the bastion that carries a second inscription band; zero for none. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	FVector2D InscribedBastion = FVector2D::ZeroVector;
};

/** Where the parts of a main gate stand on its wall edge. The walls and the walk on top of them both read it. */
struct FSurGateLayout
{
	FSurGate Build;
	/** Width of the gatehouse block along the wall, centred on the edge's midpoint. */
	double Block = 0.0;
	/** From that midpoint to the centre of each bastion, along the wall. */
	double Bastion = 0.0;
	/** The plan asks for a block too narrow for its side doors, so it is built wider. */
	bool bWidened = false;
};

/**
 * The plan of the old city as Veri/harita.json records it: metres on the ground, X east and
 * Y south (the web version's x and z). Araclar/haritayi_kur.py fills it in, so the plan lives
 * in one file and the builders only decide how each thing is built.
 */
USTRUCT(BlueprintType)
struct NEWROZ_API FSurPlan
{
	GENERATED_BODY()

	/** Corners of the outer wall, in order around the city. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	TArray<FVector2D> OuterWall;

	/** Corners that carry one of the great towers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	TArray<int32> MajorTowers;

	/** Wall edges (corner i to i + 1) with a main gate at their midpoint. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	TArray<int32> GateEdges;

	/** How each gate is built, in the order of GateEdges; a gate without an entry is the plain one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	TArray<FSurGate> Gates;

	/** Width of a gate in the plan; the gatehouse adds its piers around it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double GateWidth = 8.0;

	/** The citadel's inner wall, from where it leaves the outer wall to where it rejoins it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	TArray<FVector2D> CitadelWall;

	/** Where the citadel gate stands on that wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	FVector2D CitadelGate = FVector2D::ZeroVector;

	/** The ground inside the citadel, which the city's houses stay out of. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	TArray<FVector2D> CitadelArea;

	/** Height of the mound the palace stands on. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double MoundHeight = 0.0;

	/** The avenues, the two main ones first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	TArray<FSurRoad> Roads;

	/** Landmarks by the ids Veri/harita.json gives them. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	TMap<FName, FVector2D> Places;

	/** Unreal wants centimetres with Z up; plan Y stays on world Y so the map is not mirrored. */
	static FVector ToWorld(const FVector2D& Point, double Height = 0.0) { return FVector(Point.X, Point.Y, Height) * 100.0; }

	/** The main gate on wall edge Edge, which must be one of GateEdges. */
	FSurGateLayout GateLayout(int32 Edge) const
	{
		FSurGateLayout Layout;
		const int32 Index = GateEdges.IndexOfByKey(Edge);
		if (Gates.IsValidIndex(Index))
		{
			Layout.Build = Gates[Index];
		}
		Layout.Block = Layout.Build.BlockWidth > 0 ? Layout.Build.BlockWidth : GateWidth + 2 * SurWall::GatePier;
		// Side doors need room beside the arch, clear of the bastions that bite into the block's ends
		const double Least = Layout.Build.ArchWidth + 2 * (SurWall::SideDoorPier + SurWall::SideDoorWidth + SurWall::GateBastionBite);
		if (Layout.Build.Passages >= 3 && Layout.Block < Least)
		{
			Layout.Block = Least;
			Layout.bWidened = true;
		}
		// So a bastion hides neither a side door nor the portal's trim
		Layout.Bastion = Layout.Block / 2 + FMath::Max(SurWall::GateTowerGap, Layout.Build.BastionRadius - SurWall::GateBastionBite);
		return Layout;
	}

	/** A point inside the walls, to tell a wall's outer face from its inner one. */
	FVector2D Centre() const
	{
		FVector2D Sum = FVector2D::ZeroVector;
		for (const FVector2D& Corner : OuterWall)
		{
			Sum += Corner;
		}
		return OuterWall.IsEmpty() ? Sum : Sum / OuterWall.Num();
	}
};
