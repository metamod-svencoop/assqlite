#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "CASBaseObject.h"
#include "CASSQLItem.h"

class CASSQLGrid : public CASBaseGCObject
{
public:
    CASSQLGrid();
    ~CASSQLGrid() override;

    static CASSQLGrid* Factory(size_t row, size_t column);
    void               Set(size_t row, size_t column, CASSQLItem* pItem);

    // AngelScript API
    CASSQLItem* Get(uint32_t row, uint32_t column);
    CASSQLItem* opIndex(uint32_t row, uint32_t column);
    uint32_t    Rows();
    uint32_t    Columns();

    // GC methods
    void EnumReferences(asIScriptEngine* engine) override;
    void ReleaseReferences(asIScriptEngine* engine) override;

private:
    std::vector<std::vector<CASSQLItem*>> m_aryData;
    size_t                                m_iRow    = 0;
    size_t                                m_iColumn = 0;
};
