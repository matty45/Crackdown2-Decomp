// Kaim::CEntity (Crackdown 2): STAND-IN. RenderWare AI's (Kynapse) entity base; RuffKing's
// AI::cDynamicObstacle derives from it, and CD2's IsAIEntityOwner overrides (cProp's 0x8272C3E8) compare an entity
// pointer with the owner's dynamic obstacle, as RuffKing's do. Only the slots needed to place the virtual CD2's
// cPlayer::vf69 (0x827240B8) calls are declared: it loads slot 5 (offset 0x14) of the entity's vtable. Slot names
// are ours; the class is polymorphic in CD2 (cCharacterEntity keeps its m_name at +0x4, after the vptr).
#ifndef KAIM_CENTITY_H
#define KAIM_CENTITY_H

namespace Kaim
{
    class CEntity
    {
    public:
        virtual void vf0();
        virtual void vf1();
        virtual void vf2();
        virtual void vf3();
        virtual void vf4();
        virtual void vf5(); // slot 5: called by cPlayer::vf69 (0x827240B8)
    };
}

#endif
