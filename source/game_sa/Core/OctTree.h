/*
    Plugin-SDK file
    Authors: GTA Community. See more here
    https://github.com/DK22Pac/plugin-sdk
    Do not delete this comment block. Respect others' work!
*/
#pragma once

#include "Pool.h"

typedef CPool<class COctTree> COctTreePool;

class NOTSA_EXPORT_VTABLE COctTree {
public:
    static inline auto& ms_bFailed = StaticRef<bool>(0xBC12DC);
    static inline auto& ms_level = StaticRef<uint32>(0xBC12E0);
    static inline auto& ms_OctTreePool = StaticRef<COctTreePool>(0xBC12E4);

public:
    COctTree() = default; // 0x5A6DB0
    ~COctTree();

    static void* operator new(size_t size) noexcept;
    static void  operator delete(void* data);

    virtual bool InsertTree(uint8 red, uint8 green, uint8 blue);
    virtual void FillPalette(uint8* palette);

    static void InitPool(void* data, int32 dataSize);
    static void ShutdownPool();
    uint32      FindNearestColour(uint8 red, uint8 green, uint8 blue);
    uint32      NoOfChildren();
    void        ReduceTree();
    void        RemoveChildren();
    void        empty();

    static void InjectHooks();

    // NOTE: Public, `COctTreeBase::Reduce` writes `m_bLastStep` through a `COctTree*`
public:
    uint32               m_NumColors{};                                //!< Number of colours inserted into this node. `FillPalette` replaces it with the node's palette index
    bool                 m_bLastStep{};                                //!< Leaf node (no children)
    std::array<int16, 8> m_Children{ -1, -1, -1, -1, -1, -1, -1, -1 }; //!< Pool slot indices, -1 = no child
    uint32               m_RedSum{};
    uint32               m_GreenSum{};
    uint32               m_BlueSum{};
};
VALIDATE_SIZE(COctTree, 0x28);

extern COctTree*& gpTmpOctTree;
