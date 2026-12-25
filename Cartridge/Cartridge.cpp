#include "Cartridge.h"
#include <fstream>
#include <iostream>

bool Cartridge::Load(std::wstring &FilePath)
{
    m_Loaded = false;

    m_PRGROM.clear();
    m_CHRROM.clear();

    std::ifstream File(FilePath, std::ios::binary);
    if (!File)
        return false;

    INESHeader ROMHeader{};
    File.read(reinterpret_cast<char*>(&ROMHeader), sizeof(ROMHeader));

    if (!File || memcmp(ROMHeader.ID, "NES\x1A", 4) != 0)
        return false;

    bool IsNES2 = (ROMHeader.Flags7 & 0xC) == 8;
    if (!IsNES2 && (ROMHeader.Flags7 & 0x0C) != 0)
        return false;

    INESMetadata ROMMetadata{};
    ROMMetadata.MapperID = (ROMHeader.Flags6 >> 4) | (ROMHeader.Flags7 & 0xF0);
    ROMMetadata.SubMapperID = 0;
    ROMMetadata.PRGROMSize = ROMHeader.PRGROMSize * 0x4000;
    ROMMetadata.CHRROMSize = ROMHeader.CHRROMSize * 0x2000;

    if (IsNES2)
    {
        const UINT8* Header = reinterpret_cast<const UINT8*>(&ROMHeader);

        ROMMetadata.MapperID |= (Header[8] & 0xF) << 8;
        ROMMetadata.SubMapperID = Header[8] >> 4;

        auto RomSize = [](UINT8 Low, UINT8 High, size_t Unit) -> size_t
        {
            if (High == 0x0F)
                return (size_t(1) << (Low >> 2)) * ((Low & 3) * 2 + 1);

            return ((size_t(High) << 8) | Low) * Unit;
        };

        ROMMetadata.PRGROMSize = RomSize(Header[4], Header[9] & 0x0F, 0x4000);
        ROMMetadata.CHRROMSize = RomSize(Header[5], Header[9] >> 4, 0x2000);
        ROMMetadata.PRGRAMSize = (Header[10] & 0xF) ? size_t(64) << (Header[10] & 0xF) : 0;
    }

    ROMMetadata.HasTrainer = (ROMHeader.Flags6 & 4) != 0;
    ROMMetadata.HasBattery = (ROMHeader.Flags6 & 2) != 0;

    if ((ROMHeader.Flags6 & 8) != 0)
        ROMMetadata.MirroringMode = Mirroring::FourScreen;
    else if ((ROMHeader.Flags6 & 1) != 0)
        ROMMetadata.MirroringMode = Mirroring::Vertical;
    else
        ROMMetadata.MirroringMode = Mirroring::Horizontal;

    if (ROMHeader.PRGRAMSize)
        ROMMetadata.PRGRAMSize = ROMHeader.PRGRAMSize * 8192;
    else
        ROMMetadata.PRGRAMSize = 8192;

    if (ROMMetadata.HasTrainer == true)
        File.seekg(512, std::ios::cur);

    if (!File)
        return false;

    m_PRGROM.resize(ROMMetadata.PRGROMSize);
    File.read(reinterpret_cast<char*>(m_PRGROM.data()), ROMMetadata.PRGROMSize);
    if (!File)
    {
        m_PRGROM.clear();
        return false;
    }

    m_CHRROM.resize(ROMMetadata.CHRROMSize);
    if (ROMMetadata.CHRROMSize > 0)
    {
        File.read(reinterpret_cast<char*>(m_CHRROM.data()), ROMMetadata.CHRROMSize);
        if (!File)
        {
            m_PRGROM.clear();
            m_CHRROM.clear();
            return false;
        }
    }

    switch (m_Metadata.MapperID)
    {
    case 0:
        m_pMapper = std::make_unique<Mapper000>(m_PRGROM, m_CHRROM, m_Metadata.CHRROMSize == 0);
        break;

    default:
        return false;
    }

    m_Metadata = ROMMetadata;
    m_Loaded = true;
    return true;
}

bool Cartridge::CPURead(UINT16 Address, UINT8& Data)
{
    if (!m_Loaded || !m_pMapper)
        return false;

    return m_pMapper->CPURead(Address, Data);
}

bool Cartridge::CPUWrite(UINT16 Address, UINT8 Data)
{
    if (!m_Loaded || !m_pMapper)
        return false;

    return m_pMapper->CPUWrite(Address, Data);
}

bool Cartridge::PPURead(UINT16 Address, UINT8& Data)
{
    if (!m_Loaded || !m_pMapper)
        return false;

    return m_pMapper->PPURead(Address, Data);
}

bool Cartridge::PPUWrite(UINT16 Address, UINT8 Data)
{
    if (!m_Loaded || !m_pMapper)
        return false;

    return m_pMapper->PPUWrite(Address, Data);
}
