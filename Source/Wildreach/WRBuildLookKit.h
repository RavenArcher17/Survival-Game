#pragma once

// The block kit the tiers and their furniture are drawn with (WRBuildLookSets.cpp, WRBuildLookDecor.cpp): tinted blocks
// in a piece's space whose shade comes from where they land in the world (the corner two walls share is one corner).

#include "CoreMinimal.h"
#include "WRBuildLook.h"
#include "WRBuildSets.h"

namespace WRLookKit
{
	struct FSurf
	{
		FLinearColor Color = FLinearColor(0.3f, 0.3f, 0.3f);
		float Metal = 0.f;
		float Rough = 0.85f;
		float Glow = 0.f;
		float Pattern = WRLookPattern::Mottle;
		static FSurf Stone(const FLinearColor& C, float Rough = 0.88f) { FSurf S; S.Color = C; S.Rough = Rough; return S; }
		/** Natural rock: the stone's rock and relief with no ashlar courses (cliffs, hoodoos, crusts; 11-26). */
		static FSurf Rock(const FLinearColor& C, float Rough = 0.88f) { FSurf S; S.Color = C; S.Rough = Rough; S.Pattern = WRLookPattern::Rock; return S; }
		static FSurf Wood(const FLinearColor& C) { FSurf S; S.Color = C; S.Rough = 0.7f; S.Pattern = WRLookPattern::Grain; return S; }
		static FSurf Steel(const FLinearColor& C, float Rough = 0.42f) { FSurf S; S.Color = C; S.Metal = 0.85f; S.Rough = Rough; S.Pattern = WRLookPattern::Brushed; return S; }
		static FSurf Glass(const FLinearColor& C, float Glow = 0.f) { FSurf S; S.Color = C; S.Rough = 0.08f; S.Glow = Glow; S.Pattern = WRLookPattern::Smooth; return S; }
		static FSurf Glaze(const FLinearColor& C, float Rough = 0.25f) { FSurf S; S.Color = C; S.Rough = Rough; S.Pattern = WRLookPattern::Smooth; return S; }
		static FSurf Lit(const FLinearColor& C, float Glow) { FSurf S; S.Color = C; S.Rough = 0.5f; S.Glow = Glow; S.Pattern = WRLookPattern::Smooth; return S; }
		static FSurf Cloth(const FLinearColor& C) { FSurf S; S.Color = C; S.Rough = 0.95f; S.Pattern = WRLookPattern::Cloth; return S; }
		/** Living moss, turf (pattern 12: cushions, tips lit, no weave; 12-28: moss was plain green cloth). */
		static FSurf Moss(const FLinearColor& C) { FSurf S; S.Color = C; S.Rough = 1.f; S.Pattern = WRLookPattern::Moss; return S; }
		/** Bark, roots (pattern 13: furrows along the grain; 12-28: bark was drawn as sawn boards). */
		static FSurf Bark(const FLinearColor& C) { FSurf S; S.Color = C; S.Rough = 0.92f; S.Pattern = WRLookPattern::Bark; return S; }
		/** Glacier ice (M_BuildTinted pattern 10: level strata, scallops, snow on what faces up). */
		static FSurf Ice(const FLinearColor& C) { FSurf S; S.Color = C; S.Rough = 0.35f; S.Pattern = WRLookPattern::Ice; return S; }
		FSurf Dim(float K) const { FSurf S = *this; S.Color = Color * K; S.Color.A = 1.f; return S; }
		FSurf WithPattern(float P) const { FSurf S = *this; S.Pattern = P; return S; }
	};

	struct FKit
	{
		FKit(const FTransform& InWorld, TArray<FWRLookBlock>& InOut) : World(InWorld), Out(InOut) {}
		const FTransform& World;
		TArray<FWRLookBlock>& Out;
		/** A sub-frame inside the piece (one side of a foundation): blocks go through it first. */
		FTransform Frame = FTransform::Identity;

		FVector ToWorld(const FVector& Local) const { return World.TransformPosition(Frame.TransformPosition(Local)); }
		float Rand(const FVector& Local, int32 Salt) const { return FWRBuildLook::Hash01(ToWorld(Local), Salt); }
		float Jit(const FVector& Local, int32 Salt) const { return Rand(Local, Salt) * 2.f - 1.f; }

		FWRLookBlock& Add(const FSurf& S, const FVector& Size, const FVector& Centre, const FRotator& Rot = FRotator::ZeroRotator, EWRLookMesh Mesh = EWRLookMesh::Cube, float Dim = 1.f)
		{
			// (a thin level slab of moss grows as a lumpy pad with a ragged outline, not as a tile: 12-28)
			if (S.Pattern == WRLookPattern::Moss && Mesh == EWRLookMesh::Cube && Size.Z <= 16.f && Size.Z < FMath::Min(Size.X, Size.Y))
			{
				return Add(S, FVector(Size.X * 1.16f, Size.Y * 1.16f, FMath::Clamp(Size.Z * 1.7f, 5.f, 16.f)), Centre, (Rot.Quaternion() * FQuat(FVector::UpVector, Rand(Centre, 23) < 0.5f ? 0.f : PI)).Rotator(), EWRLookMesh::MossPad, Dim);
			}
			FWRLookBlock B;
			B.Size = Size.ComponentMax(FVector(0.4f));
			B.Centre = Frame.TransformPosition(Centre);
			B.Rot = (Frame.GetRotation() * Rot.Quaternion()).Rotator();
			B.Mat = EWRLookMat::Tinted;
			B.Mesh = Mesh;
			B.Dim = Dim;
			B.Tone = Rand(Centre, 17);
			const FVector Long = Mesh == EWRLookMesh::Crate ? FVector::XAxisVector : Mesh != EWRLookMesh::Cube ? FVector::ZAxisVector
				: Size.X >= Size.Y && Size.X >= Size.Z ? FVector::XAxisVector : Size.Y >= Size.Z ? FVector::YAxisVector : FVector::ZAxisVector;
			const FVector Dir = World.TransformVectorNoScale(B.Rot.RotateVector(Long)).GetAbs();
			B.Axis = Dir.Z > 0.7f ? 2.f : Dir.X >= Dir.Y ? 0.f : 1.f;
			B.Color = S.Color;
			B.Metal = S.Metal;
			B.Rough = S.Rough;
			B.Glow = S.Glow;
			B.Pattern = S.Pattern;
			return Out.Add_GetRef(B);
		}
		/** A rough field stone where a box of this size would lie (dry walls, rubble): one of two, turned about by where it
		 *  is, a little over size so its neighbours touch. */
		FWRLookBlock& Rubble(const FSurf& S, const FVector& Size, const FVector& Centre, const FRotator& Rot = FRotator::ZeroRotator)
		{
			const FQuat Turn = FQuat(FVector::UpVector, Rand(Centre, 29) < 0.5f ? 0.f : PI) * FQuat(FVector::ForwardVector, Rand(Centre, 31) < 0.5f ? 0.f : PI);
			return Add(S.WithPattern(WRLookPattern::Rock), Size * 1.1f, Centre, (Rot.Quaternion() * Turn).Rotator(), Rand(Centre, 37) < 0.5f ? EWRLookMesh::WallStoneA : EWRLookMesh::WallStoneB);
		}
		FWRLookBlock& Box(const FSurf& S, const FVector& Min, const FVector& Max, float Dim = 1.f)
		{
			return Add(S, Max - Min, (Min + Max) * 0.5f, FRotator::ZeroRotator, EWRLookMesh::Cube, Dim);
		}
		/** A round (or square) bar from A to B. */
		void Rod(const FSurf& S, const FVector& A, const FVector& B, float Diam, bool bSquare = false, float Dim = 1.f)
		{
			const FVector D = B - A;
			const float Len = D.Size();
			if (Len < 0.5f) return;
			Add(S, FVector(Diam, Diam, Len), (A + B) * 0.5f, FRotationMatrix::MakeFromZ(D / Len).Rotator(), bSquare ? EWRLookMesh::Cube : EWRLookMesh::Cylinder, Dim);
		}
		/** A cloth or hide hung as a slab of this size would lie, dipping SagCm in the middle (12-28: every awning and lean-to
		 *  was one flat board): strips along its X (or its Y), each following the curve. */
		void Hang(const FSurf& S, const FVector& Size, const FVector& Centre, const FRotator& Rot, float SagCm, bool bAlongY = false, int32 Strips = 8)
		{
			const FQuat Q = Rot.Quaternion();
			const float L = bAlongY ? Size.Y : Size.X, Down = Q.RotateVector(FVector::ZAxisVector).Z >= 0.f ? -4.f * SagCm : 4.f * SagCm;
			const FVector Ax = bAlongY ? FVector::YAxisVector : FVector::XAxisVector;
			for (int32 i = 0; i < Strips; ++i)
			{
				const float T0 = float(i) / Strips, T1 = float(i + 1) / Strips;
				const FVector P0 = Ax * ((T0 - 0.5f) * L) + FVector(0, 0, Down * T0 * (1.f - T0)), P1 = Ax * ((T1 - 0.5f) * L) + FVector(0, 0, Down * T1 * (1.f - T1));
				const FVector D = P1 - P0;
				const FQuat Bend = bAlongY ? FRotationMatrix::MakeFromYZ(D, FVector::ZAxisVector).ToQuat() : FRotationMatrix::MakeFromXZ(D, FVector::ZAxisVector).ToQuat();
				FSurf Strip = S;
				Strip.Color = S.Color * (0.95f + 0.1f * Rand(Centre + P0, 5));
				Strip.Color.A = S.Color.A;
				const float Ln = float(D.Size()) + 1.5f;
				Add(Strip, bAlongY ? FVector(Size.X, Ln, Size.Z) : FVector(Ln, Size.Y, Size.Z), Centre + Q.RotateVector((P0 + P1) * 0.5f), (Q * Bend).Rotator());
			}
		}
		/** A cooper's barrel standing on Foot (or lying, turned by Rot about its middle): oak staves, iron hoops. */
		void Barrel(const FSurf& Oak, const FSurf& Hoop, const FVector& Foot, float Diam, float High, const FRotator& Rot = FRotator::ZeroRotator)
		{
			const FVector C = Foot + FVector(0, 0, High * 0.5f), S(Diam, Diam, High);
			const FRotator R = (Rot.Quaternion() * FQuat(FVector::UpVector, Rand(Foot, 7) * UE_TWO_PI)).Rotator();
			Add(Oak, S, C, R, EWRLookMesh::Barrel);
			Add(Hoop, S, C, R, EWRLookMesh::Hoops);
		}
		/** A disc: a cylinder along Axis. */
		void Disc(const FSurf& S, const FVector& Centre, const FVector& Axis, float Diam, float Thick, float Dim = 1.f)
		{
			Add(S, FVector(Diam, Diam, Thick), Centre, FRotationMatrix::MakeFromZ(Axis.GetSafeNormal()).Rotator(), EWRLookMesh::Cylinder, Dim);
		}
		/** A cone from Base pointing along Dir, Length long. */
		void Spike(const FSurf& S, const FVector& Base, const FVector& Dir, float Diam, float Length)
		{
			const FVector D = Dir.GetSafeNormal();
			Add(S, FVector(Diam, Diam, Length), Base + D * (Length * 0.5f), FRotationMatrix::MakeFromZ(D).Rotator(), EWRLookMesh::Cone);
		}
		/** A crystal from Base along Dir: a six-sided prism Diam across its corners (three boxes turned 60 degrees about its
		 *  axis, as Hex) and its point (a cone, about a diameter long), Turn degrees about its axis. */
		void Crystal(const FSurf& S, const FVector& Base, const FVector& Dir, float Diam, float Length, float Turn = 0.f)
		{
			const FVector D = Dir.GetSafeNormal();
			const float Tip = FMath::Min(Length * 0.4f, Diam * 1.1f), Shaft = Length - Tip, R = Diam * 0.5f;
			const FQuat Q(FRotationMatrix::MakeFromZ(D).ToQuat());
			if (Shaft > 1.f)
			{
				for (int32 k = 0; k < 3; ++k) Add(S, FVector(R, R * 1.7320508f, Shaft), Base + D * (Shaft * 0.5f), (Q * FQuat(FVector::UpVector, FMath::DegreesToRadians(Turn + 60.f * k))).Rotator());
			}
			Add(S, FVector(Diam, Diam, Tip), Base + D * (Shaft + Tip * 0.5f), (Q * FQuat(FVector::UpVector, FMath::DegreesToRadians(Turn))).Rotator(), EWRLookMesh::Cone);
		}
		/** A regular hexagonal prism (three boxes, each R x R*sqrt3, turned 0 / 60 / 120 about Z): corners along X. */
		void Hex(const FSurf& S, float X, float Y, float Z0, float Z1, float R, float Turn = 0.f)
		{
			const float H = Z1 - Z0;
			if (H < 0.5f) return;
			for (int32 k = 0; k < 3; ++k)
			{
				Add(S, FVector(R, R * 1.7320508f, H), FVector(X, Y, (Z0 + Z1) * 0.5f), FRotator(0.f, Turn + 60.f * k, 0.f));
			}
		}
		/** Ring of N blocks round Centre in the XZ plane (an arch's voussoirs, a porthole's ring): from A0 to A1 degrees. */
		void Ring(const FSurf& S, const FVector& Centre, float R, float Depth, float Thick, int32 N, float A0 = 0.f, float A1 = 360.f, float Gap = 1.2f)
		{
			const float Step = (A1 - A0) / N;
			for (int32 i = 0; i < N; ++i)
			{
				const float A = FMath::DegreesToRadians(A0 + Step * (i + 0.5f));
				const FVector Dir(FMath::Cos(A), 0.f, FMath::Sin(A));
				const float Chord = 2.f * (R + Depth * 0.5f) * FMath::Sin(FMath::DegreesToRadians(Step * 0.5f)) - Gap;
				Add(S, FVector(Chord, Thick, Depth), Centre + Dir * (R + Depth * 0.5f), FRotator(FMath::RadiansToDegrees(A) + 90.f, 0.f, 0.f));
			}
		}
	};

	/** A tier's surfaces from its look. */
	struct FPalette
	{
		FSurf A, B, C, Glass, Glow, Trim, Dark;
		explicit FPalette(const FWRTierLook& L)
		{
			A.Color = L.A; A.Metal = L.Metal; A.Rough = L.Rough; A.Pattern = L.Metal > 0.5f ? WRLookPattern::Brushed : WRLookPattern::Mottle;
			B = FSurf::Stone(L.B, FMath::Min(0.95f, L.Rough + 0.05f));
			C = FSurf::Stone(L.C, 0.8f);
			Glass = FSurf::Glass(L.Glass, L.GlassGlow);
			Glow = FSurf::Lit(L.Glow, 0.9f);
			Trim = FSurf::Stone(L.Trim, 0.6f);
			Dark = FSurf::Stone(L.B * 0.35f, 0.95f);
		}
	};
}
