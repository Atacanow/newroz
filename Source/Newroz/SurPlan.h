#pragma once

#include "CoreMinimal.h"
#include "SurPlan.generated.h"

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

	/** Width of a gate in the plan; the gatehouse adds its piers around it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	double GateWidth = 8.0;

	/** The citadel's inner wall, from where it leaves the outer wall to where it rejoins it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	TArray<FVector2D> CitadelWall;

	/** Where the citadel gate stands on that wall. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sur")
	FVector2D CitadelGate = FVector2D::ZeroVector;

	/** Unreal wants centimetres with Z up; plan Y stays on world Y so the map is not mirrored. */
	static FVector ToWorld(const FVector2D& Point, double Height = 0.0) { return FVector(Point.X, Point.Y, Height) * 100.0; }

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
