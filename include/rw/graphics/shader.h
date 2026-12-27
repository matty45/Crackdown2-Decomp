// rw::graphics::Shader and ShaderManager: STAND-IN for RenderWare 4's shader object, 0x34 bytes in CD2. The names are those
// of the 2008 build of the library in Spore's PDB (rwgcore.h, drvshader.h), whose Direct3D 9 object is larger; the offsets
// are CD2's: Shader's initialization (0x82B930E8) clears 0x34 bytes, then stores the flags, the default dispatch callback
// (0x82B92ED8), the ID and a reference count of one; ShaderManager (0x82B936E8, 0x82B93748, 0x82B937C0) keeps the shaders
// in 128 lists by ID, linked through the last member.
#ifndef RW_GRAPHICS_SHADER_H
#define RW_GRAPHICS_SHADER_H
#include "cd2/layout.h"

namespace rw
{
    namespace graphics
    {
        class Shader;

        class ShaderManager
        {
        public:
            static void AddShader(unsigned int id, Shader *shader); // CD2 0x82B936E8
            static Shader *GetShader(unsigned int id);              // CD2 0x82B93748
            static void RemoveShader(unsigned int id);              // CD2 0x82B937C0
        };

        class Shader
        {
        public:
            // CD2's callbacks take the state flags the renderer passes on and return true.
            typedef bool (*DispatchCallback)(unsigned int flags);

            Shader() : m_id(0), m_refCount(0), m_next(0) {}
            ~Shader() { ShaderManager::RemoveShader(m_id); }
            // Ours; CD2 0x82B930E8.
            static void Initialize(Shader *shader, unsigned int id, unsigned int geomType, unsigned int flags,
                unsigned int elementTypes);
            // CD2 0x82B925F8 (Spore's D3D9RegisterData, whose callbacks take an arena iterator): what a compiled state does
            // with the data of a type. The first and the second callback release and unfix it, by the library's own.
            typedef void (*DataCallback)(void *data, void *context);
            static void RegisterData(unsigned int type, DataCallback releaseCB, DataCallback unfixCB, DataCallback refixCB);
            void AddRef() { ++m_refCount; }
            void SetDispatchCallback(DispatchCallback callback) { m_dispatchCB = callback; }
            void SetDataTypes(unsigned short numDataTypes, const unsigned short *dataTypeList)
            {
                m_numDataTypes = numDataTypes;
                m_dataTypeList = dataTypeList;
            }

        private:
            unsigned int m_flags;                   // 0x00
            unsigned int m_elementTypes;            // 0x04
            unsigned char m_unmodelled08[0x10 - 0x08];
            DispatchCallback m_dispatchCB;          // 0x10
            unsigned char m_unmodelled14[0x16 - 0x14];
            unsigned short m_numDataTypes;          // 0x16
            unsigned char m_unmodelled18[0x20 - 0x18];
            const unsigned short *m_dataTypeList;   // 0x20
            unsigned int m_id;                      // 0x24
            int m_refCount;                         // 0x28
            Shader *m_next;                         // 0x2C
            unsigned char m_unmodelled30[0x34 - 0x30];

            CD2_LAYOUT_CHECKS(Shader,
                CD2_SIZE(Shader, 0x34)
                CD2_OFFSET(Shader, m_dispatchCB, 0x10)
                CD2_OFFSET(Shader, m_numDataTypes, 0x16)
                CD2_OFFSET(Shader, m_dataTypeList, 0x20)
                CD2_OFFSET(Shader, m_id, 0x24)
                CD2_OFFSET(Shader, m_refCount, 0x28)
                CD2_OFFSET(Shader, m_next, 0x2C))
        };
    }
}
#endif // RW_GRAPHICS_SHADER_H
