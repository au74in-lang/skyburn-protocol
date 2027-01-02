// Copyright Skyburn Protocol. All Rights Reserved.

#include "Ships/SkyburnProtocolC2Gear.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"

namespace
{
	struct FGearKey
	{
		float Frame;
		FVector Location;
		float Angle;
	};
	struct FGearPart
	{
		const TCHAR* Name;
		bool bLeg;
		FVector Axis;
		const FGearKey* Keys;
		int32 Count;
	};

	const FGearKey Keys0[] = {
		{ 1.0f, FVector(26.4f, -157.52f, 46.64f), 0.0f },
		{ 10.0f, FVector(26.4f, -157.52f, 46.64f), 0.0f },
		{ 18.0f, FVector(26.4f, -157.52f, -3.739f), 0.0f },
		{ 19.0f, FVector(30.116f, -157.52f, -4.434f), 10.0f },
		{ 20.0f, FVector(33.655f, -157.52f, -5.763f), 20.0f },
		{ 21.0f, FVector(36.909f, -157.52f, -7.687f), 30.0f },
		{ 22.0f, FVector(39.78f, -157.52f, -10.146f), 40.0f },
		{ 23.0f, FVector(42.18f, -157.52f, -13.067f), 50.0f },
		{ 24.0f, FVector(44.036f, -157.52f, -16.36f), 60.0f },
		{ 25.0f, FVector(45.293f, -157.52f, -19.926f), 70.0f },
		{ 26.0f, FVector(45.911f, -157.52f, -23.655f), 80.0f },
		{ 27.0f, FVector(45.872f, -157.52f, -27.436f), 90.0f },
		{ 28.0f, FVector(45.177f, -157.52f, -31.151f), 100.0f },
		{ 29.0f, FVector(43.848f, -157.52f, -34.69f), 110.0f },
		{ 30.0f, FVector(41.924f, -157.52f, -37.945f), 120.0f },
		{ 31.0f, FVector(39.464f, -157.52f, -40.815f), 130.0f },
		{ 32.0f, FVector(36.544f, -157.52f, -43.215f), 140.0f },
		{ 33.0f, FVector(33.251f, -157.52f, -45.072f), 150.0f },
		{ 34.0f, FVector(29.686f, -157.52f, -46.328f), 160.0f },
		{ 35.0f, FVector(25.956f, -157.52f, -46.946f), 170.0f },
		{ 36.0f, FVector(22.176f, -157.52f, -46.908f), 180.0f },
		{ 48.0f, FVector(22.176f, -157.52f, 55.717f), 180.0f },
		{ 60.0f, FVector(22.176f, -157.52f, 55.717f), 180.0f },
	};
	const FGearKey Keys1[] = {
		{ 1.0f, FVector(-20.064f, -157.52f, 34.76f), 90.0f },
		{ 10.0f, FVector(-20.064f, -157.52f, 34.76f), 90.0f },
		{ 48.0f, FVector(-20.064f, -157.52f, 34.76f), 90.0f },
		{ 49.0f, FVector(-20.064f, -157.52f, 34.76f), 90.0f },
		{ 50.0f, FVector(-20.064f, -157.52f, 34.76f), 90.0f },
		{ 51.0f, FVector(-20.064f, -157.52f, 34.76f), 90.0f },
		{ 52.0f, FVector(-20.064f, -157.52f, 34.76f), 90.0f },
		{ 53.0f, FVector(-19.819f, -157.52f, 34.76f), 80.0f },
		{ 54.0f, FVector(-19.331f, -157.52f, 34.76f), 60.0f },
		{ 55.0f, FVector(-18.842f, -157.52f, 34.76f), 40.0f },
		{ 56.0f, FVector(-18.353f, -157.52f, 34.76f), 20.0f },
		{ 57.0f, FVector(-17.864f, -157.52f, 34.76f), 0.0f },
		{ 58.0f, FVector(-17.864f, -157.52f, 36.373f), 0.0f },
		{ 59.0f, FVector(-17.864f, -157.52f, 37.987f), 0.0f },
		{ 60.0f, FVector(-17.864f, -157.52f, 39.6f), 0.0f },
	};
	const FGearKey Keys2[] = {
		{ 1.0f, FVector(-23.144f, -157.52f, 32.56f), 90.0f },
		{ 10.0f, FVector(-23.144f, -157.52f, 32.56f), 90.0f },
		{ 48.0f, FVector(-23.144f, -157.52f, 32.56f), 90.0f },
		{ 49.0f, FVector(-17.287f, -157.52f, 32.56f), 70.0f },
		{ 50.0f, FVector(-11.43f, -157.52f, 32.56f), 50.0f },
		{ 51.0f, FVector(-5.573f, -157.52f, 32.56f), 30.0f },
		{ 52.0f, FVector(0.283f, -157.52f, 32.56f), 10.0f },
		{ 53.0f, FVector(3.212f, -157.52f, 32.56f), 0.0f },
		{ 54.0f, FVector(3.212f, -157.52f, 32.56f), 0.0f },
		{ 55.0f, FVector(3.212f, -157.52f, 32.56f), 0.0f },
		{ 56.0f, FVector(3.212f, -157.52f, 32.56f), 0.0f },
		{ 57.0f, FVector(3.212f, -157.52f, 32.56f), 0.0f },
		{ 58.0f, FVector(3.212f, -157.52f, 34.907f), 0.0f },
		{ 59.0f, FVector(3.212f, -157.52f, 37.253f), 0.0f },
		{ 60.0f, FVector(3.212f, -157.52f, 39.6f), 0.0f },
	};
	const FGearKey Keys3[] = {
		{ 1.0f, FVector(68.64f, -157.52f, 34.76f), 90.0f },
		{ 10.0f, FVector(68.64f, -157.52f, 34.76f), 90.0f },
		{ 48.0f, FVector(68.64f, -157.52f, 34.76f), 90.0f },
		{ 49.0f, FVector(68.64f, -157.52f, 34.76f), 90.0f },
		{ 50.0f, FVector(68.64f, -157.52f, 34.76f), 90.0f },
		{ 51.0f, FVector(68.64f, -157.52f, 34.76f), 90.0f },
		{ 52.0f, FVector(68.64f, -157.52f, 34.76f), 90.0f },
		{ 53.0f, FVector(68.395f, -157.52f, 34.76f), 80.0f },
		{ 54.0f, FVector(67.907f, -157.52f, 34.76f), 60.0f },
		{ 55.0f, FVector(67.418f, -157.52f, 34.76f), 40.0f },
		{ 56.0f, FVector(66.929f, -157.52f, 34.76f), 20.0f },
		{ 57.0f, FVector(66.44f, -157.52f, 34.76f), 0.0f },
		{ 58.0f, FVector(66.44f, -157.52f, 36.373f), 0.0f },
		{ 59.0f, FVector(66.44f, -157.52f, 37.987f), 0.0f },
		{ 60.0f, FVector(66.44f, -157.52f, 39.6f), 0.0f },
	};
	const FGearKey Keys4[] = {
		{ 1.0f, FVector(71.72f, -157.52f, 32.56f), 90.0f },
		{ 10.0f, FVector(71.72f, -157.52f, 32.56f), 90.0f },
		{ 48.0f, FVector(71.72f, -157.52f, 32.56f), 90.0f },
		{ 49.0f, FVector(65.863f, -157.52f, 32.56f), 70.0f },
		{ 50.0f, FVector(60.006f, -157.52f, 32.56f), 50.0f },
		{ 51.0f, FVector(54.149f, -157.52f, 32.56f), 30.0f },
		{ 52.0f, FVector(48.293f, -157.52f, 32.56f), 10.0f },
		{ 53.0f, FVector(45.364f, -157.52f, 32.56f), 0.0f },
		{ 54.0f, FVector(45.364f, -157.52f, 32.56f), 0.0f },
		{ 55.0f, FVector(45.364f, -157.52f, 32.56f), 0.0f },
		{ 56.0f, FVector(45.364f, -157.52f, 32.56f), 0.0f },
		{ 57.0f, FVector(45.364f, -157.52f, 32.56f), 0.0f },
		{ 58.0f, FVector(45.364f, -157.52f, 34.907f), 0.0f },
		{ 59.0f, FVector(45.364f, -157.52f, 37.253f), 0.0f },
		{ 60.0f, FVector(45.364f, -157.52f, 39.6f), 0.0f },
	};
	const FGearKey Keys5[] = {
		{ 1.0f, FVector(26.4f, 157.52f, 46.64f), 0.0f },
		{ 10.0f, FVector(26.4f, 157.52f, 46.64f), 0.0f },
		{ 18.0f, FVector(26.4f, 157.52f, -7.199f), 0.0f },
		{ 19.0f, FVector(22.62f, 157.52f, -7.161f), 10.0f },
		{ 20.0f, FVector(18.89f, 157.52f, -7.779f), 20.0f },
		{ 21.0f, FVector(15.325f, 157.52f, -9.035f), 30.0f },
		{ 22.0f, FVector(12.032f, 157.52f, -10.892f), 40.0f },
		{ 23.0f, FVector(9.112f, 157.52f, -13.292f), 50.0f },
		{ 24.0f, FVector(6.652f, 157.52f, -16.162f), 60.0f },
		{ 25.0f, FVector(4.728f, 157.52f, -19.416f), 70.0f },
		{ 26.0f, FVector(3.399f, 157.52f, -22.956f), 80.0f },
		{ 27.0f, FVector(2.704f, 157.52f, -26.672f), 90.0f },
		{ 28.0f, FVector(2.665f, 157.52f, -30.452f), 100.0f },
		{ 29.0f, FVector(3.283f, 157.52f, -34.181f), 110.0f },
		{ 30.0f, FVector(4.54f, 157.52f, -37.747f), 120.0f },
		{ 31.0f, FVector(6.396f, 157.52f, -41.04f), 130.0f },
		{ 32.0f, FVector(8.796f, 157.52f, -43.96f), 140.0f },
		{ 33.0f, FVector(11.667f, 157.52f, -46.42f), 150.0f },
		{ 34.0f, FVector(14.921f, 157.52f, -48.344f), 160.0f },
		{ 35.0f, FVector(18.46f, 157.52f, -49.673f), 170.0f },
		{ 36.0f, FVector(22.176f, 157.52f, -50.368f), 180.0f },
		{ 48.0f, FVector(22.176f, 157.52f, 55.717f), 180.0f },
		{ 60.0f, FVector(22.176f, 157.52f, 55.717f), 180.0f },
	};
	const FGearKey Keys6[] = {
		{ 1.0f, FVector(-20.064f, 157.52f, 34.76f), 90.0f },
		{ 10.0f, FVector(-20.064f, 157.52f, 34.76f), 90.0f },
		{ 48.0f, FVector(-20.064f, 157.52f, 34.76f), 90.0f },
		{ 49.0f, FVector(-20.064f, 157.52f, 34.76f), 90.0f },
		{ 50.0f, FVector(-20.064f, 157.52f, 34.76f), 90.0f },
		{ 51.0f, FVector(-20.064f, 157.52f, 34.76f), 90.0f },
		{ 52.0f, FVector(-20.064f, 157.52f, 34.76f), 90.0f },
		{ 53.0f, FVector(-19.819f, 157.52f, 34.76f), 80.0f },
		{ 54.0f, FVector(-19.331f, 157.52f, 34.76f), 60.0f },
		{ 55.0f, FVector(-18.842f, 157.52f, 34.76f), 40.0f },
		{ 56.0f, FVector(-18.353f, 157.52f, 34.76f), 20.0f },
		{ 57.0f, FVector(-17.864f, 157.52f, 34.76f), 0.0f },
		{ 58.0f, FVector(-17.864f, 157.52f, 36.373f), 0.0f },
		{ 59.0f, FVector(-17.864f, 157.52f, 37.987f), 0.0f },
		{ 60.0f, FVector(-17.864f, 157.52f, 39.6f), 0.0f },
	};
	const FGearKey Keys7[] = {
		{ 1.0f, FVector(-23.144f, 157.52f, 32.56f), 90.0f },
		{ 10.0f, FVector(-23.144f, 157.52f, 32.56f), 90.0f },
		{ 48.0f, FVector(-23.144f, 157.52f, 32.56f), 90.0f },
		{ 49.0f, FVector(-17.287f, 157.52f, 32.56f), 70.0f },
		{ 50.0f, FVector(-11.43f, 157.52f, 32.56f), 50.0f },
		{ 51.0f, FVector(-5.573f, 157.52f, 32.56f), 30.0f },
		{ 52.0f, FVector(0.283f, 157.52f, 32.56f), 10.0f },
		{ 53.0f, FVector(3.212f, 157.52f, 32.56f), 0.0f },
		{ 54.0f, FVector(3.212f, 157.52f, 32.56f), 0.0f },
		{ 55.0f, FVector(3.212f, 157.52f, 32.56f), 0.0f },
		{ 56.0f, FVector(3.212f, 157.52f, 32.56f), 0.0f },
		{ 57.0f, FVector(3.212f, 157.52f, 32.56f), 0.0f },
		{ 58.0f, FVector(3.212f, 157.52f, 34.907f), 0.0f },
		{ 59.0f, FVector(3.212f, 157.52f, 37.253f), 0.0f },
		{ 60.0f, FVector(3.212f, 157.52f, 39.6f), 0.0f },
	};
	const FGearKey Keys8[] = {
		{ 1.0f, FVector(68.64f, 157.52f, 34.76f), 90.0f },
		{ 10.0f, FVector(68.64f, 157.52f, 34.76f), 90.0f },
		{ 48.0f, FVector(68.64f, 157.52f, 34.76f), 90.0f },
		{ 49.0f, FVector(68.64f, 157.52f, 34.76f), 90.0f },
		{ 50.0f, FVector(68.64f, 157.52f, 34.76f), 90.0f },
		{ 51.0f, FVector(68.64f, 157.52f, 34.76f), 90.0f },
		{ 52.0f, FVector(68.64f, 157.52f, 34.76f), 90.0f },
		{ 53.0f, FVector(68.395f, 157.52f, 34.76f), 80.0f },
		{ 54.0f, FVector(67.907f, 157.52f, 34.76f), 60.0f },
		{ 55.0f, FVector(67.418f, 157.52f, 34.76f), 40.0f },
		{ 56.0f, FVector(66.929f, 157.52f, 34.76f), 20.0f },
		{ 57.0f, FVector(66.44f, 157.52f, 34.76f), 0.0f },
		{ 58.0f, FVector(66.44f, 157.52f, 36.373f), 0.0f },
		{ 59.0f, FVector(66.44f, 157.52f, 37.987f), 0.0f },
		{ 60.0f, FVector(66.44f, 157.52f, 39.6f), 0.0f },
	};
	const FGearKey Keys9[] = {
		{ 1.0f, FVector(71.72f, 157.52f, 32.56f), 90.0f },
		{ 10.0f, FVector(71.72f, 157.52f, 32.56f), 90.0f },
		{ 48.0f, FVector(71.72f, 157.52f, 32.56f), 90.0f },
		{ 49.0f, FVector(65.863f, 157.52f, 32.56f), 70.0f },
		{ 50.0f, FVector(60.006f, 157.52f, 32.56f), 50.0f },
		{ 51.0f, FVector(54.149f, 157.52f, 32.56f), 30.0f },
		{ 52.0f, FVector(48.293f, 157.52f, 32.56f), 10.0f },
		{ 53.0f, FVector(45.364f, 157.52f, 32.56f), 0.0f },
		{ 54.0f, FVector(45.364f, 157.52f, 32.56f), 0.0f },
		{ 55.0f, FVector(45.364f, 157.52f, 32.56f), 0.0f },
		{ 56.0f, FVector(45.364f, 157.52f, 32.56f), 0.0f },
		{ 57.0f, FVector(45.364f, 157.52f, 32.56f), 0.0f },
		{ 58.0f, FVector(45.364f, 157.52f, 34.907f), 0.0f },
		{ 59.0f, FVector(45.364f, 157.52f, 37.253f), 0.0f },
		{ 60.0f, FVector(45.364f, 157.52f, 39.6f), 0.0f },
	};
	const FGearKey Keys10[] = {
		{ 1.0f, FVector(-202.4f, -151.36f, 52.108f), 0.0f },
		{ 10.0f, FVector(-202.4f, -151.36f, 52.108f), 0.0f },
		{ 18.0f, FVector(-202.4f, -151.36f, -2.698f), 0.0f },
		{ 19.0f, FVector(-202.4f, -147.173f, -3.434f), 10.0f },
		{ 20.0f, FVector(-202.4f, -143.178f, -4.886f), 20.0f },
		{ 21.0f, FVector(-202.4f, -139.495f, -7.009f), 30.0f },
		{ 22.0f, FVector(-202.4f, -136.236f, -9.74f), 40.0f },
		{ 23.0f, FVector(-202.4f, -133.502f, -12.995f), 50.0f },
		{ 24.0f, FVector(-202.4f, -131.375f, -16.675f), 60.0f },
		{ 25.0f, FVector(-202.4f, -129.919f, -20.669f), 70.0f },
		{ 26.0f, FVector(-202.4f, -129.178f, -24.856f), 80.0f },
		{ 27.0f, FVector(-202.4f, -129.176f, -29.107f), 90.0f },
		{ 28.0f, FVector(-202.4f, -129.912f, -33.294f), 100.0f },
		{ 29.0f, FVector(-202.4f, -131.363f, -37.289f), 110.0f },
		{ 30.0f, FVector(-202.4f, -133.487f, -40.972f), 120.0f },
		{ 31.0f, FVector(-202.4f, -136.218f, -44.23f), 130.0f },
		{ 32.0f, FVector(-202.4f, -139.472f, -46.964f), 140.0f },
		{ 33.0f, FVector(-202.4f, -143.153f, -49.092f), 150.0f },
		{ 34.0f, FVector(-202.4f, -147.147f, -50.548f), 160.0f },
		{ 35.0f, FVector(-202.4f, -151.333f, -51.288f), 170.0f },
		{ 36.0f, FVector(-202.4f, -155.584f, -51.291f), 180.0f },
		{ 48.0f, FVector(-202.4f, -155.584f, 55.469f), 180.0f },
		{ 60.0f, FVector(-202.4f, -155.584f, 55.469f), 180.0f },
	};
	const FGearKey Keys11[] = {
		{ 1.0f, FVector(-202.4f, -109.12f, 38.028f), 90.0f },
		{ 10.0f, FVector(-202.4f, -109.12f, 38.028f), 90.0f },
		{ 48.0f, FVector(-202.4f, -109.12f, 38.028f), 90.0f },
		{ 49.0f, FVector(-202.4f, -109.12f, 38.028f), 90.0f },
		{ 50.0f, FVector(-202.4f, -109.12f, 38.028f), 90.0f },
		{ 51.0f, FVector(-202.4f, -109.12f, 38.028f), 90.0f },
		{ 52.0f, FVector(-202.4f, -109.12f, 38.028f), 90.0f },
		{ 53.0f, FVector(-202.4f, -109.365f, 38.028f), 80.0f },
		{ 54.0f, FVector(-202.4f, -109.853f, 38.028f), 60.0f },
		{ 55.0f, FVector(-202.4f, -110.342f, 38.028f), 40.0f },
		{ 56.0f, FVector(-202.4f, -110.831f, 38.028f), 20.0f },
		{ 57.0f, FVector(-202.4f, -111.32f, 38.028f), 0.0f },
		{ 58.0f, FVector(-202.4f, -111.32f, 39.642f), 0.0f },
		{ 59.0f, FVector(-202.4f, -111.32f, 41.255f), 0.0f },
		{ 60.0f, FVector(-202.4f, -111.32f, 42.868f), 0.0f },
	};
	const FGearKey Keys12[] = {
		{ 1.0f, FVector(-202.4f, -106.04f, 35.828f), 90.0f },
		{ 10.0f, FVector(-202.4f, -106.04f, 35.828f), 90.0f },
		{ 48.0f, FVector(-202.4f, -106.04f, 35.828f), 90.0f },
		{ 49.0f, FVector(-202.4f, -111.897f, 35.828f), 70.0f },
		{ 50.0f, FVector(-202.4f, -117.754f, 35.828f), 50.0f },
		{ 51.0f, FVector(-202.4f, -123.611f, 35.828f), 30.0f },
		{ 52.0f, FVector(-202.4f, -129.467f, 35.828f), 10.0f },
		{ 53.0f, FVector(-202.4f, -132.396f, 35.828f), 0.0f },
		{ 54.0f, FVector(-202.4f, -132.396f, 35.828f), 0.0f },
		{ 55.0f, FVector(-202.4f, -132.396f, 35.828f), 0.0f },
		{ 56.0f, FVector(-202.4f, -132.396f, 35.828f), 0.0f },
		{ 57.0f, FVector(-202.4f, -132.396f, 35.828f), 0.0f },
		{ 58.0f, FVector(-202.4f, -132.396f, 38.175f), 0.0f },
		{ 59.0f, FVector(-202.4f, -132.396f, 40.522f), 0.0f },
		{ 60.0f, FVector(-202.4f, -132.396f, 42.868f), 0.0f },
	};
	const FGearKey Keys13[] = {
		{ 1.0f, FVector(-202.4f, -197.824f, 38.028f), 90.0f },
		{ 10.0f, FVector(-202.4f, -197.824f, 38.028f), 90.0f },
		{ 48.0f, FVector(-202.4f, -197.824f, 38.028f), 90.0f },
		{ 49.0f, FVector(-202.4f, -197.824f, 38.028f), 90.0f },
		{ 50.0f, FVector(-202.4f, -197.824f, 38.028f), 90.0f },
		{ 51.0f, FVector(-202.4f, -197.824f, 38.028f), 90.0f },
		{ 52.0f, FVector(-202.4f, -197.824f, 38.028f), 90.0f },
		{ 53.0f, FVector(-202.4f, -197.579f, 38.028f), 80.0f },
		{ 54.0f, FVector(-202.4f, -197.091f, 38.028f), 60.0f },
		{ 55.0f, FVector(-202.4f, -196.602f, 38.028f), 40.0f },
		{ 56.0f, FVector(-202.4f, -196.113f, 38.028f), 20.0f },
		{ 57.0f, FVector(-202.4f, -195.624f, 38.028f), 0.0f },
		{ 58.0f, FVector(-202.4f, -195.624f, 39.642f), 0.0f },
		{ 59.0f, FVector(-202.4f, -195.624f, 41.255f), 0.0f },
		{ 60.0f, FVector(-202.4f, -195.624f, 42.868f), 0.0f },
	};
	const FGearKey Keys14[] = {
		{ 1.0f, FVector(-202.4f, -200.904f, 35.828f), 90.0f },
		{ 10.0f, FVector(-202.4f, -200.904f, 35.828f), 90.0f },
		{ 48.0f, FVector(-202.4f, -200.904f, 35.828f), 90.0f },
		{ 49.0f, FVector(-202.4f, -195.047f, 35.828f), 70.0f },
		{ 50.0f, FVector(-202.4f, -189.19f, 35.828f), 50.0f },
		{ 51.0f, FVector(-202.4f, -183.333f, 35.828f), 30.0f },
		{ 52.0f, FVector(-202.4f, -177.477f, 35.828f), 10.0f },
		{ 53.0f, FVector(-202.4f, -174.548f, 35.828f), 0.0f },
		{ 54.0f, FVector(-202.4f, -174.548f, 35.828f), 0.0f },
		{ 55.0f, FVector(-202.4f, -174.548f, 35.828f), 0.0f },
		{ 56.0f, FVector(-202.4f, -174.548f, 35.828f), 0.0f },
		{ 57.0f, FVector(-202.4f, -174.548f, 35.828f), 0.0f },
		{ 58.0f, FVector(-202.4f, -174.548f, 38.175f), 0.0f },
		{ 59.0f, FVector(-202.4f, -174.548f, 40.522f), 0.0f },
		{ 60.0f, FVector(-202.4f, -174.548f, 42.868f), 0.0f },
	};
	const FGearKey Keys15[] = {
		{ 1.0f, FVector(-202.4f, 151.36f, 52.108f), 0.0f },
		{ 10.0f, FVector(-202.4f, 151.36f, 52.108f), 0.0f },
		{ 18.0f, FVector(-202.4f, 151.36f, -2.698f), 0.0f },
		{ 19.0f, FVector(-202.4f, 147.173f, -3.434f), 10.0f },
		{ 20.0f, FVector(-202.4f, 143.178f, -4.886f), 20.0f },
		{ 21.0f, FVector(-202.4f, 139.495f, -7.009f), 30.0f },
		{ 22.0f, FVector(-202.4f, 136.236f, -9.74f), 40.0f },
		{ 23.0f, FVector(-202.4f, 133.502f, -12.995f), 50.0f },
		{ 24.0f, FVector(-202.4f, 131.375f, -16.675f), 60.0f },
		{ 25.0f, FVector(-202.4f, 129.919f, -20.669f), 70.0f },
		{ 26.0f, FVector(-202.4f, 129.178f, -24.856f), 80.0f },
		{ 27.0f, FVector(-202.4f, 129.176f, -29.107f), 90.0f },
		{ 28.0f, FVector(-202.4f, 129.912f, -33.294f), 100.0f },
		{ 29.0f, FVector(-202.4f, 131.363f, -37.289f), 110.0f },
		{ 30.0f, FVector(-202.4f, 133.487f, -40.972f), 120.0f },
		{ 31.0f, FVector(-202.4f, 136.218f, -44.23f), 130.0f },
		{ 32.0f, FVector(-202.4f, 139.472f, -46.964f), 140.0f },
		{ 33.0f, FVector(-202.4f, 143.153f, -49.092f), 150.0f },
		{ 34.0f, FVector(-202.4f, 147.147f, -50.548f), 160.0f },
		{ 35.0f, FVector(-202.4f, 151.333f, -51.288f), 170.0f },
		{ 36.0f, FVector(-202.4f, 155.584f, -51.291f), 180.0f },
		{ 48.0f, FVector(-202.4f, 155.584f, 55.469f), 180.0f },
		{ 60.0f, FVector(-202.4f, 155.584f, 55.469f), 180.0f },
	};
	const FGearKey Keys16[] = {
		{ 1.0f, FVector(-202.4f, 197.824f, 38.028f), 90.0f },
		{ 10.0f, FVector(-202.4f, 197.824f, 38.028f), 90.0f },
		{ 48.0f, FVector(-202.4f, 197.824f, 38.028f), 90.0f },
		{ 49.0f, FVector(-202.4f, 197.824f, 38.028f), 90.0f },
		{ 50.0f, FVector(-202.4f, 197.824f, 38.028f), 90.0f },
		{ 51.0f, FVector(-202.4f, 197.824f, 38.028f), 90.0f },
		{ 52.0f, FVector(-202.4f, 197.824f, 38.028f), 90.0f },
		{ 53.0f, FVector(-202.4f, 197.579f, 38.028f), 80.0f },
		{ 54.0f, FVector(-202.4f, 197.091f, 38.028f), 60.0f },
		{ 55.0f, FVector(-202.4f, 196.602f, 38.028f), 40.0f },
		{ 56.0f, FVector(-202.4f, 196.113f, 38.028f), 20.0f },
		{ 57.0f, FVector(-202.4f, 195.624f, 38.028f), 0.0f },
		{ 58.0f, FVector(-202.4f, 195.624f, 39.642f), 0.0f },
		{ 59.0f, FVector(-202.4f, 195.624f, 41.255f), 0.0f },
		{ 60.0f, FVector(-202.4f, 195.624f, 42.868f), 0.0f },
	};
	const FGearKey Keys17[] = {
		{ 1.0f, FVector(-202.4f, 200.904f, 35.828f), 90.0f },
		{ 10.0f, FVector(-202.4f, 200.904f, 35.828f), 90.0f },
		{ 48.0f, FVector(-202.4f, 200.904f, 35.828f), 90.0f },
		{ 49.0f, FVector(-202.4f, 195.047f, 35.828f), 70.0f },
		{ 50.0f, FVector(-202.4f, 189.19f, 35.828f), 50.0f },
		{ 51.0f, FVector(-202.4f, 183.333f, 35.828f), 30.0f },
		{ 52.0f, FVector(-202.4f, 177.477f, 35.828f), 10.0f },
		{ 53.0f, FVector(-202.4f, 174.548f, 35.828f), 0.0f },
		{ 54.0f, FVector(-202.4f, 174.548f, 35.828f), 0.0f },
		{ 55.0f, FVector(-202.4f, 174.548f, 35.828f), 0.0f },
		{ 56.0f, FVector(-202.4f, 174.548f, 35.828f), 0.0f },
		{ 57.0f, FVector(-202.4f, 174.548f, 35.828f), 0.0f },
		{ 58.0f, FVector(-202.4f, 174.548f, 38.175f), 0.0f },
		{ 59.0f, FVector(-202.4f, 174.548f, 40.522f), 0.0f },
		{ 60.0f, FVector(-202.4f, 174.548f, 42.868f), 0.0f },
	};
	const FGearKey Keys18[] = {
		{ 1.0f, FVector(-202.4f, 109.12f, 38.028f), 90.0f },
		{ 10.0f, FVector(-202.4f, 109.12f, 38.028f), 90.0f },
		{ 48.0f, FVector(-202.4f, 109.12f, 38.028f), 90.0f },
		{ 49.0f, FVector(-202.4f, 109.12f, 38.028f), 90.0f },
		{ 50.0f, FVector(-202.4f, 109.12f, 38.028f), 90.0f },
		{ 51.0f, FVector(-202.4f, 109.12f, 38.028f), 90.0f },
		{ 52.0f, FVector(-202.4f, 109.12f, 38.028f), 90.0f },
		{ 53.0f, FVector(-202.4f, 109.365f, 38.028f), 80.0f },
		{ 54.0f, FVector(-202.4f, 109.853f, 38.028f), 60.0f },
		{ 55.0f, FVector(-202.4f, 110.342f, 38.028f), 40.0f },
		{ 56.0f, FVector(-202.4f, 110.831f, 38.028f), 20.0f },
		{ 57.0f, FVector(-202.4f, 111.32f, 38.028f), 0.0f },
		{ 58.0f, FVector(-202.4f, 111.32f, 39.642f), 0.0f },
		{ 59.0f, FVector(-202.4f, 111.32f, 41.255f), 0.0f },
		{ 60.0f, FVector(-202.4f, 111.32f, 42.868f), 0.0f },
	};
	const FGearKey Keys19[] = {
		{ 1.0f, FVector(-202.4f, 106.04f, 35.828f), 90.0f },
		{ 10.0f, FVector(-202.4f, 106.04f, 35.828f), 90.0f },
		{ 48.0f, FVector(-202.4f, 106.04f, 35.828f), 90.0f },
		{ 49.0f, FVector(-202.4f, 111.897f, 35.828f), 70.0f },
		{ 50.0f, FVector(-202.4f, 117.754f, 35.828f), 50.0f },
		{ 51.0f, FVector(-202.4f, 123.611f, 35.828f), 30.0f },
		{ 52.0f, FVector(-202.4f, 129.467f, 35.828f), 10.0f },
		{ 53.0f, FVector(-202.4f, 132.396f, 35.828f), 0.0f },
		{ 54.0f, FVector(-202.4f, 132.396f, 35.828f), 0.0f },
		{ 55.0f, FVector(-202.4f, 132.396f, 35.828f), 0.0f },
		{ 56.0f, FVector(-202.4f, 132.396f, 35.828f), 0.0f },
		{ 57.0f, FVector(-202.4f, 132.396f, 35.828f), 0.0f },
		{ 58.0f, FVector(-202.4f, 132.396f, 38.175f), 0.0f },
		{ 59.0f, FVector(-202.4f, 132.396f, 40.522f), 0.0f },
		{ 60.0f, FVector(-202.4f, 132.396f, 42.868f), 0.0f },
	};
	const FGearPart Parts[] = {
		{ TEXT("SM_LoanSkiff_C2_Gear_FL"), true, FVector(0.0f, -1.0f, 0.0f), Keys0, UE_ARRAY_COUNT(Keys0) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_FL_Aft"), false, FVector(0.0f, -1.0f, 0.0f), Keys1, UE_ARRAY_COUNT(Keys1) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_FL_Aft_B"), false, FVector(0.0f, -1.0f, 0.0f), Keys2, UE_ARRAY_COUNT(Keys2) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_FL_Fore"), false, FVector(-0.0f, 1.0f, -0.0f), Keys3, UE_ARRAY_COUNT(Keys3) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_FL_Fore_B"), false, FVector(-0.0f, 1.0f, -0.0f), Keys4, UE_ARRAY_COUNT(Keys4) },
		{ TEXT("SM_LoanSkiff_C2_Gear_FR"), true, FVector(-0.0f, 1.0f, -0.0f), Keys5, UE_ARRAY_COUNT(Keys5) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_FR_Aft"), false, FVector(0.0f, -1.0f, 0.0f), Keys6, UE_ARRAY_COUNT(Keys6) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_FR_Aft_B"), false, FVector(0.0f, -1.0f, 0.0f), Keys7, UE_ARRAY_COUNT(Keys7) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_FR_Fore"), false, FVector(-0.0f, 1.0f, -0.0f), Keys8, UE_ARRAY_COUNT(Keys8) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_FR_Fore_B"), false, FVector(-0.0f, 1.0f, -0.0f), Keys9, UE_ARRAY_COUNT(Keys9) },
		{ TEXT("SM_LoanSkiff_C2_Gear_RL"), true, FVector(1.0f, -0.0f, 0.0f), Keys10, UE_ARRAY_COUNT(Keys10) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_RL_Inner"), false, FVector(-1.0f, 0.0f, -0.0f), Keys11, UE_ARRAY_COUNT(Keys11) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_RL_Inner_B"), false, FVector(-1.0f, 0.0f, -0.0f), Keys12, UE_ARRAY_COUNT(Keys12) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_RL_Outer"), false, FVector(1.0f, -0.0f, 0.0f), Keys13, UE_ARRAY_COUNT(Keys13) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_RL_Outer_B"), false, FVector(1.0f, -0.0f, 0.0f), Keys14, UE_ARRAY_COUNT(Keys14) },
		{ TEXT("SM_LoanSkiff_C2_Gear_RR"), true, FVector(-1.0f, 0.0f, -0.0f), Keys15, UE_ARRAY_COUNT(Keys15) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_RR_Outer"), false, FVector(-1.0f, 0.0f, -0.0f), Keys16, UE_ARRAY_COUNT(Keys16) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_RR_Outer_B"), false, FVector(-1.0f, 0.0f, -0.0f), Keys17, UE_ARRAY_COUNT(Keys17) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_RR_Inner"), false, FVector(1.0f, -0.0f, 0.0f), Keys18, UE_ARRAY_COUNT(Keys18) },
		{ TEXT("SM_LoanSkiff_C2_GearDoor_RR_Inner_B"), false, FVector(1.0f, -0.0f, 0.0f), Keys19, UE_ARRAY_COUNT(Keys19) },
	};

	UStaticMeshComponent* FindPart(AActor* Owner, int32 Index)
	{
		TArray<UStaticMeshComponent*> Components;
		Owner->GetComponents<UStaticMeshComponent>(Components);
		const FName Tag(*FString::Printf(TEXT("C2GearPart_%d"), Index));
		for (UStaticMeshComponent* C : Components)
		{
			if (IsValid(C) && C->ComponentTags.Contains(Tag))
			{
				return C;
			}
		}
		return nullptr;
	}
}

namespace SkyburnC2Gear
{
	bool IsGearMesh(const UStaticMesh* Mesh)
	{
		return Mesh && Mesh->GetPathName() == TEXT("/Game/Art/Skiff/Retractable/SM_LoanSkiff_C2_Retractable.SM_LoanSkiff_C2_Retractable");
	}

	UStaticMesh* LoadHull()
	{
		if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Skiff/Retractable/SM_LoanSkiff_C2_Retractable.SM_LoanSkiff_C2_Retractable"), nullptr, LOAD_NoWarn | LOAD_Quiet))
		{
			return Mesh;
		}
		return LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/Skiff/SM_LoanSkiff_C2.SM_LoanSkiff_C2"));
	}

	void Clear(AActor* Owner)
	{
		if (!Owner) return;
		TArray<UStaticMeshComponent*> Components;
		Owner->GetComponents<UStaticMeshComponent>(Components);
		for (UStaticMeshComponent* C : Components)
		{
			if (IsValid(C) && C->ComponentTags.Contains(FName(TEXT("C2RetractableGear"))))
			{
				C->DestroyComponent();
			}
		}
	}

	void Setup(AActor* Owner, UStaticMeshComponent* Hull)
	{
		if (!Owner || !Hull || Owner->IsTemplate()) return;
		if (!IsGearMesh(Hull->GetStaticMesh()))
		{
			Clear(Owner);
			return;
		}
		for (int32 i = 0; i < UE_ARRAY_COUNT(Parts); ++i)
		{
			const FGearPart& P = Parts[i];
			UStaticMeshComponent* C = FindPart(Owner, i);
			const bool bNew = C == nullptr;
			if (bNew)
			{
				C = NewObject<UStaticMeshComponent>(Owner, NAME_None, RF_Transient);
				C->SetMobility(EComponentMobility::Movable);
				C->SetupAttachment(Hull);
				C->ComponentTags.Add(TEXT("C2RetractableGear"));
				C->ComponentTags.Add(*FString::Printf(TEXT("C2GearPart_%d"), i));
				const FString Path = FString::Printf(TEXT("/Game/Art/Skiff/Retractable/%s.%s"), P.Name, P.Name);
				C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, *Path));
				C->SetGenerateOverlapEvents(false);
				C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				C->SetRelativeLocation(P.Keys[0].Location);
				C->SetRelativeRotation(FQuat(P.Axis.GetSafeNormal(), FMath::DegreesToRadians(-P.Keys[0].Angle)));
				C->RegisterComponent();
			}
		}
		Apply(Owner, 1.f);
	}

	// Alpha 1 = deployed with doors open; alpha 0 = retracted with doors closed.
	void Apply(AActor* Owner, float Alpha)
	{
		if (!Owner) return;
		const float Frame = FMath::Lerp(60.f, 1.f, FMath::Clamp(Alpha, 0.f, 1.f));
		TArray<UStaticMeshComponent*> Components;
		Owner->GetComponents<UStaticMeshComponent>(Components);
		for (UStaticMeshComponent* C : Components)
		{
			if (!IsValid(C) || !C->ComponentTags.Contains(FName(TEXT("C2RetractableGear"))) || C->ComponentTags.Num() < 2) continue;
			FString IndexText = C->ComponentTags[1].ToString();
			IndexText.RemoveFromStart(TEXT("C2GearPart_"));
			const int32 Index = FCString::Atoi(*IndexText);
			if (Index < 0 || Index >= UE_ARRAY_COUNT(Parts)) continue;
			const FGearPart& P = Parts[Index];
			int32 K = 0;
			while (K + 2 < P.Count && Frame > P.Keys[K + 1].Frame) ++K;
			const FGearKey& A = P.Keys[K];
			const FGearKey& B = P.Keys[K + 1];
			const float T = FMath::Clamp((Frame - A.Frame) / FMath::Max(0.001f, B.Frame - A.Frame), 0.f, 1.f);
			const FVector Location = FMath::Lerp(A.Location, B.Location, T);
			const float Angle = FMath::Lerp(A.Angle, B.Angle, T);
			// The mirrored Y axis reverses the Blender rotation in Unreal.
			C->SetRelativeLocationAndRotation(Location, FQuat(P.Axis.GetSafeNormal(), FMath::DegreesToRadians(-Angle)));

			const ECollisionEnabled::Type Desired = P.bLeg && Alpha >= 0.999f ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision;
			if (C->GetCollisionEnabled() != Desired)
			{
				C->SetCollisionResponseToAllChannels(ECR_Ignore);
				C->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
				C->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
				C->SetCollisionEnabled(Desired);
			}
		}
	}

	bool TraceGround(AActor* Owner, UStaticMeshComponent* Hull, float MaxDistance, FHitResult& Hit)
	{
		if (!Owner || !Hull || !Owner->GetWorld()) return false;
		const FVector Base = Hull->GetComponentLocation();
		const FVector Start = Base + FVector(0.f, 0.f, 100.f);
		const FVector End = Base - FVector(0.f, 0.f, MaxDistance);
		FCollisionQueryParams Params(SCENE_QUERY_STAT(SkyburnC2Ground), false, Owner);
		TArray<AActor*> Attached;
		Owner->GetAttachedActors(Attached);
		Params.AddIgnoredActors(Attached);
		FHitResult StaticHit, DynamicHit;
		const bool bStatic = Owner->GetWorld()->LineTraceSingleByChannel(StaticHit, Start, End, ECC_WorldStatic, Params) && StaticHit.bBlockingHit;
		const bool bDynamic = Owner->GetWorld()->LineTraceSingleByChannel(DynamicHit, Start, End, ECC_WorldDynamic, Params) && DynamicHit.bBlockingHit;
		if (bDynamic && DynamicHit.GetActor() && DynamicHit.GetActor()->IsA<APawn>())
		{
			if (bStatic) Hit = StaticHit;
			return bStatic;
		}
		if (bStatic && bDynamic)
		{
			Hit = StaticHit.Distance <= DynamicHit.Distance ? StaticHit : DynamicHit;
			return true;
		}
		if (bStatic) { Hit = StaticHit; return true; }
		if (bDynamic) { Hit = DynamicHit; return true; }
		return false;
	}
}
