#include "PPU2C02.h"
#include "../Cartridge/Cartridge.h"
#include <iostream>

void PPU2C02::ConnectCartridge(Cartridge* pCartridge)
{
	m_pCartridge = pCartridge;
    if (m_pCartridge)
        m_HorizontalMirroring = m_pCartridge->IsHorizontalMirroring();
}

void PPU2C02::Reset()
{
    m_Status = 0;
    m_Mask = 0;
    m_Control = 0;
    m_OAMAddress = 0;
    m_Scanline = 261;
    m_Cycle = 0;
    m_FrameComplete = false;
    m_Screen.assign(256 * 240, 0xFF000000); //Black
    m_VRAMAddress = 0;
    m_TemporaryVRAMAddress = 0;
    m_FineX = 0;
    m_AddressLatch = false;
    m_DataBuffer = 0;
    m_ScrollX = 0;
    m_ScrollY = 0;
}

void PPU2C02::Clock()
{
    if (m_Cycle == 0 && m_Scanline >= 0 && m_Scanline < 240)
    {
        RenderScanline(m_Scanline);
    }

    if (m_Scanline == 241 && m_Cycle == 1)
    {
        m_Status |= 0x80;

        if (m_Control & 0x80)
            m_NMIRequested = true;
    }

    if (m_Scanline == 261 && m_Cycle == 1)
        m_Status &= ~0xE0;

    bool Rendering = (m_Mask & 0x18) != 0;
    bool Visible = m_Scanline < 240;
    bool PreRender = m_Scanline == 261;
    if (Rendering && (Visible || PreRender))
    {
        if (m_Cycle == 256)
            IncrementY();

        if (m_Cycle == 257)   // reload horizontal bits
            m_VRAMAddress = (m_VRAMAddress & ~0x041F) | (m_TemporaryVRAMAddress & 0x041F);

        if (PreRender && m_Cycle == 280)   // reload vertical bits
            m_VRAMAddress = (m_VRAMAddress & ~0x7BE0) | (m_TemporaryVRAMAddress & 0x7BE0);
    }

    ++m_Cycle;

    if (m_Cycle >= 341)
    {
        m_Cycle = 0;
        ++m_Scanline;

        if (m_Scanline >= 262)
        {
            m_Scanline = 0;
            m_FrameComplete = true;
        }
    }
}

bool PPU2C02::FrameComplete()
{
    if (m_FrameComplete == true)
    {
        m_FrameComplete = false;
        return true;
    }

    return false;
}

UINT PPU2C02::GetColor(UINT8 Palette, UINT8 Pixel)
{
    static UINT32 Colors[64] =
    {
        0x666666, 0x002A88, 0x1412A7, 0x3B00A4,
        0x5C007E, 0x6E0040, 0x6C0600, 0x561D00,
        0x333500, 0x0B4800, 0x005200, 0x004F08,
        0x00404D, 0x000000, 0x000000, 0x000000,

        0xADADAD, 0x155FD9, 0x4240FF, 0x7527FE,
        0xA01ACC, 0xB71E7B, 0xB53120, 0x994E00,
        0x6B6D00, 0x388700, 0x0C9300, 0x008F32,
        0x007C8D, 0x000000, 0x000000, 0x000000,

        0xFFFFFF, 0x64B0FF, 0x9290FF, 0xC676FF,
        0xF36AFF, 0xFE6ECC, 0xFE8170, 0xEA9E22,
        0xBCBE00, 0x88D800, 0x5CE430, 0x45E082,
        0x48CDDE, 0x4F4F4F, 0x000000, 0x000000,

        0xFFFFFF, 0xC0DFFF, 0xD3D2FF, 0xE8C8FF,
        0xFAC2FF, 0xFEC4EA, 0xFECCC5, 0xF7D8A5,
        0xE4E594, 0xCFEF96, 0xBDF4AB, 0xB3F3CC,
        0xB5EBF2, 0xB8B8B8, 0x000000, 0x000000
    };

    UINT8 Address = (Pixel == 0) ? 0 : ((Palette & 7) << 2) | (Pixel & 3);
    UINT8 ColorIndex = PPURead(0x3F00 + Address) & 0x3F;
    UINT32 Color = Colors[ColorIndex];
    UINT8 R = (Color >> 16) & 0xFF;
    UINT8 G = (Color >> 8) & 0xFF;
    UINT8 B = Color & 0xFF;
    return 0xFF000000 | (static_cast<UINT32>(B) << 16) | (static_cast<UINT32>(G) << 8) | R;
}

UINT8 PPU2C02::PPURead(UINT16 Address)
{
    Address &= 0x3FFF;
    UINT8 Data = 0;

    if (Address <= 0x1FFF && m_pCartridge != nullptr)
        m_pCartridge->PPURead(Address, Data);
    else if (Address >= 0x2000 && Address <= 0x3EFF)
    {
        Address &= 0xFFF;

        UINT16 Table = Address >> 10;
        UINT16 Offset = Address & 0x3FF;

        if (m_HorizontalMirroring)
        {
            if (Table == 0 || Table == 1)
                Table = 0;
            else
                Table = 1;
        }
        else
        {
            Table &= 1;
        }

        Data = m_NameTable[Table][Offset];
    }
    else if (Address >= 0x3F00)
    {
        Address &= 0x1F;

        if (Address == 0x10) Address = 0x0;
        if (Address == 0x14) Address = 0x4;
        if (Address == 0x18) Address = 0x8;
        if (Address == 0x1C) Address = 0xC;

        Data = m_PaletteTable[Address];
    }

    return Data;
}

void PPU2C02::PPUWrite(UINT16 Address, UINT8 Data)
{
    Address &= 0x3FFF;

    if (Address <= 0x1FFF)
    {
        if (m_pCartridge != nullptr)
            m_pCartridge->PPUWrite(Address, Data);
    }
    else if (Address >= 0x2000 && Address <= 0x3EFF)
    {
        Address &= 0xFFF;

        UINT16 Table = Address >> 10;
        UINT16 Offset = Address & 0x3FF;

        if (m_HorizontalMirroring)
        {
            if (Table == 0 || Table == 1)
                Table = 0;
            else
                Table = 1;
        }
        else
        {
            Table &= 1;
        }

        m_NameTable[Table][Offset] = Data;
    }
    else if (Address >= 0x3F00)
    {
        Address &= 0x1F;

        if (Address == 0x10) Address = 0x0;
        if (Address == 0x14) Address = 0x4;
        if (Address == 0x18) Address = 0x8;
        if (Address == 0x1C) Address = 0xC;

        m_PaletteTable[Address] = Data & 0x3F;
    }
}

UINT8 PPU2C02::CPURead(UINT16 Address, bool ReadOnly)
{
    UINT8 Data = 0;
    Address &= 7;

    switch (Address)
    {
    case 2: // PPUSTATUS
        Data = (m_Status & 0xE0) | (m_DataBuffer & 0x1F);

        if (!ReadOnly)
        {
            m_Status &= ~0x80;
            m_AddressLatch = false;
        }
        break;

    case 4: // OAMDATA
        Data = m_OAM[m_OAMAddress];
        break;

    case 7: // PPUDATA
        Data = m_DataBuffer;

        if (!ReadOnly)
        {
            m_DataBuffer = PPURead(m_VRAMAddress);

            if (m_VRAMAddress >= 0x3F00)
                Data = m_DataBuffer;

            m_VRAMAddress += (m_Control & 4) ? 32 : 1;
            m_VRAMAddress &= 0x7FFF;
        }
        break;
    }

    return Data;
}

void PPU2C02::CPUWrite(UINT16 Address, UINT8 Data)
{
    Address &= 7;

    switch (Address)
    {
    case 0: // PPUCTRL
        m_Control = Data;
        m_TemporaryVRAMAddress = (m_TemporaryVRAMAddress & 0xF3FF) | ((Data & 3) << 10);
        break;

    case 1: // PPUMASK
        m_Mask = Data;
        break;

    case 3: // OAMADDR
        m_OAMAddress = Data;
        break;

    case 4: // OAMDATA
        m_OAM[m_OAMAddress++] = Data;
        break;

    case 5: // PPUSCROLL
        if (!m_AddressLatch)
        {
            m_ScrollX = Data;
            m_FineX = Data & 7;
            m_TemporaryVRAMAddress = (m_TemporaryVRAMAddress & 0xFFE0) | (Data >> 3);
            m_AddressLatch = true;
        }
        else
        {
            m_ScrollY = Data;
            m_TemporaryVRAMAddress = (m_TemporaryVRAMAddress & 0x8C1F) | ((Data & 0xF8) << 2) | ((Data & 7) << 12);
            m_AddressLatch = false;
        }
        break;

    case 6: // PPUADDR
        if (!m_AddressLatch)
        {
            m_TemporaryVRAMAddress = (m_TemporaryVRAMAddress & 0xFF) | ((Data & 0x3F) << 8);
            m_AddressLatch = true;
        }
        else
        {
            m_TemporaryVRAMAddress = (m_TemporaryVRAMAddress & 0xFF00) | Data;
            m_VRAMAddress = m_TemporaryVRAMAddress;
            m_AddressLatch = false;
        }
        break;

    case 7: // PPUDATA
        PPUWrite(m_VRAMAddress, Data);
        m_VRAMAddress += (m_Control & 4) ? 32 : 1;
        m_VRAMAddress &= 0x7FFF;
        break;
    }
}

std::vector<UINT>& PPU2C02::GetScreen()
{
    return m_Screen;
}

void PPU2C02::RenderScanline(INT16 Scanline)
{
    if (Scanline < 0 || Scanline >= 240)
        return;

    if (!(m_Mask & 8))
    {
        UINT Color = GetColor(0, 0);

        for (UINT X = 0; X < 256; ++X)
            m_Screen[Scanline * 256 + X] = Color;

        return;
    }

    UINT16 PatternTable = (m_Control & 0x10) ? 0x1000 : 0x0000;
    bool IsBackgroundOpaque[256]{};

    for (UINT X = 0; X < 256; ++X)
    {
        int Offset = X + m_FineX;
        int CoarseX = (m_VRAMAddress & 0x1F) + (Offset >> 3);
        int CoarseY = (m_VRAMAddress >> 5) & 0x1F;
        int FineY = (m_VRAMAddress >> 12) & 7;
        UINT16 NameTable = m_VRAMAddress & 0x0C00;
        if (CoarseX >= 32)
        {
            CoarseX -= 32;
            NameTable ^= 0x0400;
        }

        UINT8 PixelX = Offset & 7;
        UINT8 TileID = PPURead(0x2000 | NameTable | (CoarseY << 5) | CoarseX);
        UINT8 Attribute = PPURead(0x23C0 | NameTable | ((CoarseY >> 2) << 3) | (CoarseX >> 2));
        UINT8 Shift = ((CoarseY & 2) << 1) | (CoarseX & 2);
        UINT8 Palette = (Attribute >> Shift) & 0x03;
        UINT16 TileAddress = PatternTable + TileID * 16 + FineY;
        UINT8 Plane0 = PPURead(TileAddress);
        UINT8 Plane1 = PPURead(TileAddress + 8);
        UINT8 Bit = 7 - PixelX;
        UINT8 Pixel = ((Plane1 >> Bit) & 1) << 1 | ((Plane0 >> Bit) & 1);
        if (Pixel == 0)
            Palette = 0;

        IsBackgroundOpaque[X] = Pixel != 0;
        m_Screen[Scanline * 256 + X] = GetColor(Palette, Pixel);
    }

    if (!(m_Mask & 0x10))
    return;

    bool Claimed[256]{};
    int Height = (m_Control & 0x20) ? 16 : 8;
    int Count = 0;

    for (int i = 0; i < 64 && Count < 8; ++i)
    {
        UINT8 SpriteY = m_OAM[i * 4 + 0];
        UINT8 Tile    = m_OAM[i * 4 + 1];
        UINT8 Attr    = m_OAM[i * 4 + 2];
        UINT8 SpriteX = m_OAM[i * 4 + 3];

        int Row = Scanline - (SpriteY + 1);
        if (Row < 0 || Row >= Height)
            continue;
        ++Count;

        if (Attr & 0x80)
            Row = Height - 1 - Row;

        UINT16 Table = (m_Control & 0x08) ? 0x1000 : 0x0000;
        if (Height == 16)
        {
            Table = (Tile & 1) ? 0x1000 : 0x0000;
            Tile &= 0xFE;
            if (Row >= 8) { ++Tile; Row -= 8; }
        }

        UINT16 TileAddress = Table + Tile * 16 + Row;
        UINT8 Plane0 = PPURead(TileAddress);
        UINT8 Plane1 = PPURead(TileAddress + 8);

        for (int Col = 0; Col < 8; ++Col)
        {
            int X = SpriteX + Col;
            if (X > 255)
                break;

            int Bit = (Attr & 0x40) ? Col : 7 - Col;
            UINT8 Pixel = (((Plane1 >> Bit) & 1) << 1) | ((Plane0 >> Bit) & 1);
            if (Pixel == 0 || Claimed[X])
                continue;
            Claimed[X] = true;

            if (i == 0 && IsBackgroundOpaque[X] && X < 255)
                m_Status |= 0x40;

            if (!(Attr & 0x20) || !IsBackgroundOpaque[X])
                m_Screen[Scanline * 256 + X] = GetColor(4 + (Attr & 3), Pixel);
        }
    }
}

void PPU2C02::IncrementY()
{
    if ((m_VRAMAddress & 0x7000) != 0x7000)
    {
        m_VRAMAddress += 0x1000;
        return;
    }

    m_VRAMAddress &= ~0x7000;
    int Y = (m_VRAMAddress >> 5) & 0x1F;
    if (Y == 29)
    {
        Y = 0;
        m_VRAMAddress ^= 0x800;
    }
    else if (Y == 31)
        Y = 0;
    else
        ++Y;

    m_VRAMAddress = (m_VRAMAddress & ~0x3E0) | (Y << 5);
}
