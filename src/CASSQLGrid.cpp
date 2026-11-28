#include "CASSQLGrid.h"

namespace
{
asIScriptEngine* GetScriptEngine()
{
    if (ASEXT_GetScriptEngine)
    {
        if (auto* engine = ASEXT_GetScriptEngine())
            return engine;
    }
    auto* manager = ASEXT_GetServerManager ? ASEXT_GetServerManager() : nullptr;
    return manager ? manager->scriptEngine : nullptr;
}
} // namespace

CASSQLGrid::CASSQLGrid() = default;

CASSQLGrid::~CASSQLGrid()
{
    for (auto& row : m_aryData)
    {
        for (CASSQLItem* item : row)
        {
            if (item != nullptr)
                item->Release();
        }
        row.clear();
    }
    m_aryData.clear();
}

void CASSQLGrid::EnumReferences(asIScriptEngine* engine)
{
    if (!engine)
        return;

    asITypeInfo* itemType = engine->GetTypeInfoByName("CSQLItem");
    if (!itemType)
        return;

    for (const auto& row : m_aryData)
    {
        for (CASSQLItem* item : row)
        {
            if (item != nullptr)
                engine->ForwardGCEnumReferences(item, itemType);
        }
    }
}

void CASSQLGrid::ReleaseReferences(asIScriptEngine* /*engine*/)
{
    for (auto& row : m_aryData)
    {
        for (CASSQLItem*& item : row)
        {
            if (item != nullptr)
            {
                item->Release();
                item = nullptr;
            }
        }
    }
}

CASSQLGrid* CASSQLGrid::Factory(size_t row, size_t column)
{
    CASSQLGrid* obj = new CASSQLGrid();
    obj->m_iRow     = row;
    obj->m_iColumn  = column;
    obj->m_aryData.resize(row);
    for (size_t i = 0; i < row; i++)
    {
        obj->m_aryData[i].resize(column, nullptr);
    }

    asIScriptEngine* engine = GetScriptEngine();
    if (engine)
    {
        asITypeInfo* type = engine->GetTypeInfoByName("CSQLGrid");
        if (type)
            engine->NotifyGarbageCollectorOfNewObject(obj, type);
    }
    return obj;
}

void CASSQLGrid::Set(size_t row, size_t column, CASSQLItem* pItem)
{
    if (row >= m_iRow || column >= m_iColumn)
    {
        if (pItem != nullptr)
            pItem->Release();
        return;
    }

    if (m_aryData[row][column] != nullptr)
        m_aryData[row][column]->Release();
    m_aryData[row][column] = pItem;
}

CASSQLItem* CASSQLGrid::Get(uint32_t row, uint32_t column)
{
    if (row >= m_iRow || column >= m_iColumn)
        return nullptr;

    CASSQLItem* pItem = m_aryData[row][column];
    if (pItem != nullptr)
        pItem->AddRef();
    return pItem;
}

CASSQLItem* CASSQLGrid::opIndex(uint32_t row, uint32_t column)
{
    return Get(row, column);
}

uint32_t CASSQLGrid::Rows()
{
    return static_cast<uint32_t>(m_iRow);
}

uint32_t CASSQLGrid::Columns()
{
    return static_cast<uint32_t>(m_iColumn);
}
