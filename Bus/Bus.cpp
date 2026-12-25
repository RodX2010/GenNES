#include "Bus.h"

UINT8 Bus::CPURead(UINT16 Address)
{
    UINT8 Data = 0;
    if (Address <= 0x1FFF)
        Data = m_RAM[Address & 0x7FF];
    else if (Address >= 0x4020 && m_pCartridge != nullptr)
        m_pCartridge->CPURead(Address, Data);
    else if (Address >= 0x2000 && Address <= 0x3FFF)
        Data = m_pPPU->CPURead(Address & 7);
    else if (Address == 0x4016)
    {
        if (m_Strobe)
            m_ButtonShift = m_Buttons;

        Data = m_ButtonShift & 1;
        m_ButtonShift = (m_ButtonShift >> 1) | 0x80;
    }
    else if (Address == 0x4017)
    {
        if (m_Strobe)
            m_ButtonShift2 = m_Buttons2;

        Data = m_ButtonShift2 & 1;
        m_ButtonShift2 = (m_ButtonShift2 >> 1) | 0x80;
    }
    else if (Address == 0x4015 && m_pAPU != nullptr)
        Data = m_pAPU->ReadStatus();

    return Data;
}

void Bus::CPUWrite(UINT16 Address, UINT8 Data)
{
    if (Address <= 0x1FFF)
        m_RAM[Address & 0x7FF] = Data;
    else if (Address >= 0x4020 && m_pCartridge != nullptr)
        m_pCartridge->CPUWrite(Address, Data);
    else if (Address >= 0x2000 && Address <= 0x3FFF)
        m_pPPU->CPUWrite(Address & 0x0007, Data);
    else if (Address == 0x4016)
    {
        m_Strobe = Data & 1;
        if (m_Strobe)
        {
            m_ButtonShift = m_Buttons;
            m_ButtonShift2 = m_Buttons2;
        }
    }
    else if (Address == 0x4014)
    {
        UINT16 Base = static_cast<UINT16>(Data) << 8;
        for (UINT16 i = 0; i < 256; ++i)
            m_pPPU->CPUWrite(4, CPURead(Base + i));
    }
    else if (m_pAPU != nullptr && ((Address >= 0x4000 && Address <= 0x4013) || Address == 0x4015 || Address == 0x4017))
        m_pAPU->CPUWrite(Address, Data);
}

void Bus::ConnectCartridge(Cartridge* pCartridge)
{
    m_pCartridge = pCartridge;
}

void Bus::ConnectPPU(PPU2C02* pPPU)
{
    m_pPPU = pPPU;
}

void Bus::ConnectAPU(APU2A03* pAPU)
{
    m_pAPU = pAPU;
}

void Bus::PPUClock()
{
    if (m_pPPU != nullptr)
    {
        m_pPPU->Clock();
    }
}
