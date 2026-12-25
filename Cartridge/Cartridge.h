#pragma once
#include <Windows.h>
#include <vector>
#include <string>
#include "../Mapper/Mapper.h"
#include <memory>

struct INESHeader
{
    UINT8 ID[4];
    UINT8 PRGROMSize;
    UINT8 CHRROMSize;
    UINT8 Flags6;
    UINT8 Flags7;
    UINT8 PRGRAMSize;
    UINT8 Flags9;
    UINT8 Flags10;
    UINT8 Reserved[5];
};

enum class Mirroring
{
    Horizontal,
    Vertical,
    FourScreen
};

struct INESMetadata
{
    UINT16 MapperID;
    UINT8 SubMapperID;
    UINT32 PRGROMSize;
    UINT32 CHRROMSize;
    UINT32 PRGRAMSize;
    UINT32 PRGNVRAMSize;
    Mirroring MirroringMode;
    bool HasTrainer;
    bool HasBattery;
};

class Cartridge
{
public:
    bool Load(std::wstring &FilePath);
    bool CPURead(UINT16 Address, UINT8 &Data);
    bool CPUWrite(UINT16 Address, UINT8 Data);
    bool PPURead(UINT16 Address, UINT8 &Data);
    bool PPUWrite(UINT16 Address, UINT8 Data);

    bool IsLoaded()
    {
        return m_Loaded; 
    }

    INESMetadata &GetMetadata()
    {
        return m_Metadata;
    }

    std::vector<UINT8> &GetPRGROM()
    {
        return m_PRGROM;
    }

    std::vector<UINT8> &GetCHRROM()
    {
        return m_CHRROM;
    }
    
    bool IsHorizontalMirroring()
    {
        return m_Metadata.MirroringMode == Mirroring::Horizontal;
    }

private:
    bool m_Loaded = false;
    INESMetadata m_Metadata{};
    std::vector<UINT8> m_PRGROM;
    std::vector<UINT8> m_CHRROM;
    std::unique_ptr<Mapper> m_pMapper;
};