// Fun_Runtime::Mtx: STAND-IN for the 0x40-byte, 16-byte-aligned matrix. RuffKing's wraps an XMMATRIX (its inline
// constructor builds the identity with vector code); CD2's is older: four OldVec3 rows, each built by OldVec3's
// three-float constructor in the matrix constructor's member-initializer list. That leaves each row's fourth word
// untouched, and the inlined constructor keeps the matrix's address in a register it never reads (the `addi rX,
// this, 0x20` of cBasePatrolRouteEvent's constructor 0x824BFA80 and cNetGameSpawnPoint's 0x8284D908), which body
// assignments of the same values do not. Row names are ours, after RuffKing's GetRight/GetUp/GetAt/GetPos.
#ifndef FUN_RUNTIME_MTX_H
#define FUN_RUNTIME_MTX_H

#include "cd2/layout.h"
#include <ppcintrinsics.h>
#include "fun_runtime/oldvec3.h"
#include "fun_runtime/vec3.h"
#include "fun_runtime/vec4.h"

namespace Fun_Runtime
{
    __declspec(align(16)) class Mtx
    {
    public:
        OldVec3 m_Right;
        OldVec3 m_Up;
        OldVec3 m_At;
        OldVec3 m_Pos;

        Mtx() : m_Right(1.0f, 0.0f, 0.0f), m_Up(0.0f, 1.0f, 0.0f), m_At(0.0f, 0.0f, 1.0f), m_Pos(0.0f, 0.0f, 0.0f) {}

        // RuffKing/Burn declare it inline here, too. The compiler leaves it out of line at /Ob1: CD2 has one copy,
        // 0x823CDD98, called from 368 sites. Every row goes through its accessor's by-value result: cGrappler's unoptimized
        // TickBoltFlying (0x82632510) reserves four vectors for them. The callers see this body under LTCG:
        // cPickupBase::SetPosition (0x8270A460) schedules the code after its call as CD2 does only when the constructor is
        // inline in the header, not when another file defines it.
        Mtx(const Mtx &In) : m_Right(In.GetRight()), m_Up(In.GetUp()), m_At(In.GetAt()), m_Pos(In.GetPos()) {}

        // RuffKing's names; its const ones return a reference, CD2's the row by value (all four words): 0x823CF268 and
        // 0x823CF240 are GetAt and GetPos out of line. The row is read as a Vec4: cBody::IsUpsideDown (0x82684338) and
        // PushMtx (0x82772138) copy it to a stack slot with two doubleword loads and stores.
        Vec3 GetRight() const { return Vec3(reinterpret_cast<const Vec4 &>(m_Right)); }
        Vec3 GetUp() const { return Vec3(reinterpret_cast<const Vec4 &>(m_Up)); }
        Vec3 GetAt() const { return Vec3(reinterpret_cast<const Vec4 &>(m_At)); }
        Vec3 GetPos() const { return Vec3(reinterpret_cast<const Vec4 &>(m_Pos)); }

        // Ours: a row in place, for the functions here that change one. RuffKing has non-const GetRight() and so on for this;
        // CD2 has not: cGrappler::SpawnBolt (0x82633FF0) calls the by-value GetPos on a matrix it could change.
        Vec3 &RowRight() { return reinterpret_cast<Vec3 &>(m_Right); }
        Vec3 &RowUp() { return reinterpret_cast<Vec3 &>(m_Up); }
        Vec3 &RowAt() { return reinterpret_cast<Vec3 &>(m_At); }
        Vec3 &RowPos() { return reinterpret_cast<Vec3 &>(m_Pos); }
        const Vec3 &RowRight() const { return reinterpret_cast<const Vec3 &>(m_Right); }
        const Vec3 &RowUp() const { return reinterpret_cast<const Vec3 &>(m_Up); }
        const Vec3 &RowAt() const { return reinterpret_cast<const Vec3 &>(m_At); }
        const Vec3 &RowPos() const { return reinterpret_cast<const Vec3 &>(m_Pos); }

        // RuffKing's SetRight/SetUp/SetAt/SetPos(float, float, float). ScriptToMtx (0x82772460) loads a vector's z, y and
        // x before it stores them, which is the evaluation of three float arguments; the overloads for an OldVec3 are ours.
        // The first three are expanded even in cGrappler's unoptimized SpawnBolt (0x82633FF0): its frame has three words
        // for each of SetRight and SetUp, and none for SetPos.
        __forceinline void SetRight(float x, float y, float z) { m_Right.x = x; m_Right.y = y; m_Right.z = z; }
        __forceinline void SetUp(float x, float y, float z) { m_Up.x = x; m_Up.y = y; m_Up.z = z; }
        __forceinline void SetAt(float x, float y, float z) { m_At.x = x; m_At.y = y; m_At.z = z; }
        void SetPos(float x, float y, float z) { m_Pos.x = x; m_Pos.y = y; m_Pos.z = z; }
        // RuffKing's and Burn's (out of line there); CD2 expands it into Reaper::InitBehaviour (0x824B2B08), where the
        // matrix's address stays in a register nothing reads, which assigning the members in place does not give.
        Mtx &SetIdentity()
        {
            m_Right.Set(1.0f, 0.0f, 0.0f);
            m_Up.Set(0.0f, 1.0f, 0.0f);
            m_At.Set(0.0f, 0.0f, 1.0f);
            m_Pos.Set(0.0f, 0.0f, 0.0f);
            return *this;
        }
        void SetRight(const OldVec3 &vec) { SetRight(vec.x, vec.y, vec.z); }
        void SetUp(const OldVec3 &vec) { SetUp(vec.x, vec.y, vec.z); }
        void SetAt(const OldVec3 &vec) { SetAt(vec.x, vec.y, vec.z); }
        void SetPos(const OldVec3 &vec) { SetPos(vec.x, vec.y, vec.z); }

        // RuffKing's names. CD2 has a copy of each out of line (0x8240C980, 0x8240C9A0, 0x8240C9C0 and 0x823CF220), which
        // loads z, y and x before it stores them, as three float arguments are; a row's fourth word stays untouched.
        void SetRight(const Vec3 &vec) { SetRight(vec.x, vec.y, vec.z); }
        void SetUp(const Vec3 &vec) { SetUp(vec.x, vec.y, vec.z); }
        void SetAt(const Vec3 &vec) { SetAt(vec.x, vec.y, vec.z); }
        void SetPos(const Vec3 &vec) { SetPos(vec.x, vec.y, vec.z); }

        // RuffKing's name: the three basis rows become a uniform scale.
        void ScaleSet(float fScale)
        {
            SetRight(fScale, 0.0f, 0.0f);
            SetUp(0.0f, fScale, 0.0f);
            SetAt(0.0f, 0.0f, fScale);
        }

        // RuffKing's name (it takes the vector by value): scales the three basis rows, all four words of each. CD2 expands
        // it where cSucknBlowGun sizes its effects (0x82638EA0, 0x82639020, 0x82639180).
        Mtx &ScalePre(const Vec3 &scale)
        {
            RowRight() *= scale.x;
            RowUp() *= scale.y;
            RowAt() *= scale.z;
            return *this;
        }

        // RuffKing/Burn name (their out-of-line body 0x8272D2B8): rotates the translation by the
        // matrix's basis and adds it to this matrix's position row.
        Mtx &TranslatePre(Vec3 const &translation);

        // Burn's is compiler-generated: it assigns row by row with the vector's operator=. CD2 copies all four rows as
        // vectors, fourth words included (0x8284D870), and cLoadBay::Update (0x827079F8) alternates the loads and stores
        // as those four assignments do; four pairs of load and store intrinsics load every row first.
        Mtx &operator=(const Mtx &other)
        {
            RowRight() = other.RowRight();
            RowUp() = other.RowUp();
            RowAt() = other.RowAt();
            RowPos() = other.RowPos();
            return *this;
        }

        // RuffKing's name: the affine product, this matrix applied first; the fourth column of both is taken as (0, 0, 0, 1).
        // CD2 has no copy: cProp::AttachVFX (0x822C33E8) expands it three times, each row as one multiply-add chain.
        __forceinline Mtx operator*(const Mtx &MatB) const
        {
            const __vector4 vZero = __vspltisb(0);
            Mtx mResult;
            mResult.RowRight() = TransRow(m_Right, MatB, vZero);
            mResult.RowUp() = TransRow(m_Up, MatB, vZero);
            mResult.RowAt() = TransRow(m_At, MatB, vZero);
            mResult.RowPos() = TransRow(m_Pos, MatB, MatB.RowPos());
            return mResult;
        }

    private:
        // Ours, one row of the product: the row's x, y and z times the matrix's basis rows, plus vAdd.
        static __forceinline Vec3 TransRow(const OldVec3 &row, const Mtx &MatB, __vector4 vAdd)
        {
            const __vector4 vRow = reinterpret_cast<const Vec3 &>(row);
            __vector4 vResult = __vmaddfp(__vspltw(vRow, 0), MatB.RowRight(), vAdd);
            vResult = __vmaddfp(__vspltw(vRow, 1), MatB.RowUp(), vResult);
            return Vec3(__vmaddfp(__vspltw(vRow, 2), MatB.RowAt(), vResult));
        }

    public:
        CD2_LAYOUT_CHECKS(Mtx,
            CD2_SIZE(Mtx, 0x40)
            CD2_OFFSET(Mtx, m_Right, 0x0)
            CD2_OFFSET(Mtx, m_Up, 0x10)
            CD2_OFFSET(Mtx, m_At, 0x20)
            CD2_OFFSET(Mtx, m_Pos, 0x30))
    };

    // RuffKing's name (its cGameBase slot 98 copies it, as CD2's 0x82651D68 does); CD2 0x831F6660.
    extern const Mtx IdentityMtx;

    // RuffKing's name (inline in its header too, where it takes the vector by value). CD2's one copy, 0x82358D68, rotates
    // the vector it is given in place and returns it (cProp::AttachVFX assigns the result to the same variable). It is the
    // XDK's function: the matrix goes through a stack copy, its unused fourth row included. The result is stored with the
    // two doubleword copies of a Vec4, not the four words of a Vec3.
    inline Vec3 &TransVector(Vec3 &V, const Mtx &M)
    {
        const Vec3 vSource(V.x, V.y, V.z);
        const Vec4 vResult = XMVector3TransformNormal(vSource, reinterpret_cast<const XMMATRIX &>(M));
        reinterpret_cast<Vec4 &>(V) = vResult;
        return V;
    }

    // Burn's name (inline in its header): inverts an orthonormal matrix in place and returns it. CD2 0x82307F00.
    Mtx &Invert(Mtx &In);

    // Name ours: TransVector's counterpart for a point, which it moves in place. CD2 has no copy: cOBBox::IsPenetratingPoint (0x8230F908)
    // expands it and stores the product straight into the vector.
    inline Vec3 &TransPointInPlace(Vec3 &V, const Mtx &M)
    {
        const Vec3 vSource(V.x, V.y, V.z);
        V.v = XMVector3Transform(vSource, reinterpret_cast<const XMMATRIX &>(M));
        return V;
    }

    // Burn's name and parameters (inline in its header too): the point times the affine matrix. CD2 has no copy:
    // cVirtualCamera::ProjectPoint (0x82537360) and cMorphSection::IsValidHitLocation (0x825FC970) expand it. The
    // point's x, y and z are taken out for a new one whose w is 1; the product is the XDK's function.
    __forceinline Vec3 TransPoint(const Vec3 vPoint, const Mtx &M)
    {
        const Vec3 vSource(vPoint.x, vPoint.y, vPoint.z);
        const XMMATRIX &matrix = reinterpret_cast<const XMMATRIX &>(M);
        return Vec3(XMVector3Transform(vSource, matrix));
    }

    // RuffKing's name (inline in its header too): Dest becomes the rotation whose at row is Source's direction. CD2 has
    // one copy, 0x8226D990. The right row is built from the y axis, or from the x axis when Source is nearly vertical.
    inline void Vec3ToRotMtx(Mtx &Dest, const Vec3 &Source)
    {
        Dest.SetPos(ZeroVec);
        Dest.RowAt() = Source;
        Dest.RowAt().Normalize();
        if (Dest.m_At.x > 0.1f || Dest.m_At.x < -0.1f || Dest.m_At.z > 0.1f || Dest.m_At.z < -0.1f)
            Dest.RowRight() = CrossProduct(Dest.RowAt(), YAxis);
        else
            Dest.RowRight() = CrossProduct(Dest.RowAt(), reinterpret_cast<const Vec3 &>(XAxis));
        Dest.RowRight().Normalize();
        Dest.RowUp() = CrossProduct(Dest.RowRight(), Dest.RowAt());
        Dest.RowRight() *= -1.0f;
    }

    // RuffKing's name (inline in its header too): the matrix at vPosition whose at row points along vAt. CD2 has one
    // copy, 0x82537B50: it stores the position's three floats into a local and then calls the matrix copy constructor
    // for the result. RuffKing's build copies its local too. `return matrix;` would build the result in place.
    inline Mtx CreateOrthonormal(const Vec3 &vPosition, const Vec3 &vAt)
    {
        Mtx matrix;
        Vec3ToRotMtx(matrix, vAt);
        matrix.SetPos(vPosition);
        return Mtx(matrix);
    }
}

#endif
