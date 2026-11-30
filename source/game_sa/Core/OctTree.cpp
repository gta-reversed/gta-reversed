#include "StdInc.h"

#include "OctTree.h"
auto& gpTmpOctTree = StaticRef<COctTree*>(0xBC12D8);

// 0x5A7400
COctTree::~COctTree() {
    empty();
}

// 0x5A7410
void* COctTree::operator new(size_t size) noexcept {
    return ms_OctTreePool.New();
}

// 0x5A7420
void COctTree::operator delete(void* data) {
    ms_OctTreePool.Delete(static_cast<COctTree*>(data));
}

// 0x5A7460
void COctTree::InitPool(void* data, int32 dataSize) {
    const auto cap = dataSize / (sizeof(COctTree) + 1);
    ms_OctTreePool = {
        cap,
        data,
        (uint8*)(data) + sizeof(COctTree) * cap
    };
    ms_OctTreePool.SetDealWithNoMemory(true);
}

// 0x5A6F70
void COctTree::ShutdownPool() {
    ms_OctTreePool.Flush();
}

// 0x5A75B0
bool COctTree::InsertTree(uint8 red, uint8 green, uint8 blue) {
    const auto childIdx = ( // todo: magic
        ((red   << ms_level >> 5) & 4) +
        ((green << ms_level >> 6) & 2) +
        ((blue  << ms_level >> 7) & 1)
    );
    ++ms_level;

    m_RedSum += red;
    m_GreenSum += green;
    m_BlueSum += blue;
    m_NumColors++;

    if (ms_level == m_Children.size() || m_bLastStep) {
        ms_level = 0;
        m_bLastStep = true;
        RemoveChildren();
        return m_NumColors == 1;
    }

    COctTree* treeElement{};
    if (m_Children[childIdx] >= 0) {
        treeElement = ms_OctTreePool.GetAt(m_Children[childIdx]);
    } else {
        treeElement = new COctTree;
        if (!treeElement) {
            ms_bFailed = true;
            return false;
        }
        m_Children[childIdx] = (int16)ms_OctTreePool.GetIndex(treeElement);
    }

// todo (Izzotop): review fix_bugs
#ifdef FIX_BUGS
    if (!treeElement)
        return false;
#endif

    bool bTreeInserted = treeElement->InsertTree(red, green, blue);

    if (ms_bFailed && treeElement->m_NumColors < 2) {
        delete treeElement;
        m_Children[childIdx] = -1;
        return false;
    }

    return bTreeInserted;
}

// 0x5A70F0
void COctTree::FillPalette(uint8* palette) {
    if (m_bLastStep) {
        auto* const colors     = reinterpret_cast<RwRGBA*>(palette);
        colors[ms_level].red   = m_RedSum / m_NumColors;
        colors[ms_level].green = m_GreenSum / m_NumColors;
        colors[ms_level].blue  = m_BlueSum / m_NumColors;
        colors[ms_level].alpha = 128;
        m_NumColors            = ms_level++;
        return;
    }

    for (const auto child : m_Children) {
        if (child >= 0) {
            ms_OctTreePool.GetAt(child)->FillPalette(palette);
        }
    }
}

// 0x5A71E0
uint32 COctTree::FindNearestColour(uint8 red, uint8 green, uint8 blue) {
    if (m_bLastStep) {
        return m_NumColors;
    }

    COctTree* treeElement = this;
    do {
        auto child = ((red >> 5) & 4) + ((green >> 6) & 2) + (blue >> 7); // todo: magic
        auto treeIndex = treeElement->m_Children[child];
        treeElement    = ms_OctTreePool.GetAt(treeIndex);
        // useless permutation
        red   *= 2;
        green *= 2;
        blue  *= 2;
    } while (!treeElement->m_bLastStep);

    return treeElement->m_NumColors;
}

// 0x5A6DE0
uint32 COctTree::NoOfChildren() {
    uint32 numOfChildren = 0;
    for (auto& child : m_Children) {
        if (child >= 0) {
            numOfChildren++;
        }
    }
    return numOfChildren;
}

// 0x5A7040
void COctTree::ReduceTree() {
    static auto& s_LastTotalLevels = StaticRef<uint32>(0xBC12D4);

    if (m_bLastStep) {
        return;
    }

    ms_level++;

    uint32 currentLevel = 0;
    uint32 totalLevels = 0;
    for (auto& children : m_Children) {
        if (children < 0) {
            continue;
        }
        currentLevel++;
        if (COctTree* tree = ms_OctTreePool.GetAt(children)) {
            tree->ReduceTree();
            totalLevels += tree->m_NumColors;
        }
    }

    if (currentLevel >= 2 && (totalLevels < s_LastTotalLevels || !gpTmpOctTree)) {
        s_LastTotalLevels = totalLevels;
        gpTmpOctTree = this;
    }

    ms_level--;
}

// 0x5A74F0
void COctTree::RemoveChildren() {
    for (auto& children : m_Children) {
        if (children < 0) {
            continue;
        }
        COctTree* elem = ms_OctTreePool.GetAt(children);
        delete elem;
        children = -1;
    }
}

// 0x5A6FC0
void COctTree::empty() {
    m_NumColors = 0;
    m_RedSum    = 0;
    m_GreenSum  = 0;
    m_BlueSum   = 0;
    RemoveChildren();
    m_bLastStep = false;
}

void COctTree::InjectHooks() {
    RH_ScopedVirtualClass(COctTree, 0x867170, 2);
    RH_ScopedCategory("Core");

    RH_ScopedConstructorInstall(0x5A6DB0, "", {});
    RH_ScopedDestructorInstall(0x5A7400);
    RH_ScopedInstall(operator new, 0x5A7410);
    RH_ScopedInstall(operator delete, 0x5A7420);
    RH_ScopedInstall(InitPool, 0x5A7460);
    RH_ScopedInstall(ShutdownPool, 0x5A6F70);
    RH_ScopedInstall(FindNearestColour, 0x5A71E0);
    RH_ScopedInstall(NoOfChildren, 0x5A6DE0, { .StackArgumentsToPreserve = 0, .PreserveRegisters = true }); // `COctTreeBase::Insert` keeps `this` in ECX across the call (0x5A7813)
    RH_ScopedInstall(ReduceTree, 0x5A7040);
    RH_ScopedInstall(RemoveChildren, 0x5A74F0);
    RH_ScopedInstall(empty, 0x5A6FC0);
    RH_ScopedVMTInstall(InsertTree, 0x5A75B0);
    RH_ScopedVMTInstall(FillPalette, 0x5A70F0);
}
