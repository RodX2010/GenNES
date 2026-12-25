#pragma once
#include <Windows.h>
#include "../Cartridge/Cartridge.h"
#include "../PPU/PPU2C02.h"
#include "../APU/APU2A03.h"

class Bus
{
public:
    UINT8 CPURead(UINT16 Address);
    void CPUWrite(UINT16 Address, UINT8 Data);
    void ConnectCartridge(Cartridge* pCartridge);
    void ConnectPPU(PPU2C02 *pPPU);
    void ConnectAPU(APU2A03 *pAPU);
    void PPUClock();

    UINT8 m_Buttons = 0;
    UINT8 m_Buttons2 = 0;
private:
    UINT8 m_RAM[2048]{};
    UINT8 m_ButtonShift = 0;
    UINT8 m_ButtonShift2 = 0;
    bool m_Strobe = false;
    Cartridge *m_pCartridge = nullptr;
    PPU2C02 *m_pPPU = nullptr;
    APU2A03 *m_pAPU = nullptr;
};