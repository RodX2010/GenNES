#pragma once
#include <Windows.h>
#include <vector>

class Cartridge;

class PPU2C02
{
public:
    void ConnectCartridge(Cartridge *pCartridge);
    void Reset();
    void Clock();
    bool FrameComplete();
    UINT GetColor(UINT8 Palette, UINT8 Pixel);
    UINT8 PPURead(UINT16 Address);
    void PPUWrite(UINT16 Address, UINT8 Data);
    UINT8 CPURead(UINT16 Address, bool ReadOnly = false);
    void CPUWrite(UINT16 Address, UINT8 Data);
    std::vector<UINT>& GetScreen();
    bool NMIRequested()
    {
        return m_NMIRequested;
    }

    void SetNMIRequested(bool Value)
    {
        m_NMIRequested = Value;
    }

private:
    void RenderScanline(INT16 Scanline);
    void IncrementY();

    Cartridge *m_pCartridge = nullptr;
    UINT8 m_NameTable[2][1024]{};
    UINT8 m_PaletteTable[32]{};
    UINT8 m_OAM[256]{};
    UINT8 m_Status = 0;
    UINT8 m_Mask = 0;
    UINT8 m_Control = 0;
    UINT8 m_OAMAddress = 0;
    INT16 m_Scanline = 0;
    INT16 m_Cycle = 0;
    bool m_FrameComplete = false;
    std::vector<UINT> m_Screen;
    bool m_HorizontalMirroring = true;
    UINT16 m_VRAMAddress = 0;
    UINT16 m_TemporaryVRAMAddress = 0;
    UINT8 m_FineX = 0;
    bool m_AddressLatch = false;
    UINT8 m_DataBuffer = 0;
    UINT8 m_ScrollX = 0;
    UINT8 m_ScrollY = 0;
    bool m_NMIRequested = false;
};