#pragma once
#include <Windows.h>
#include <vector>

class Mapper
{
public:
    virtual ~Mapper() = default;

    virtual bool CPURead(UINT16 Address, UINT8 &Data) = 0;
    virtual bool CPUWrite(UINT16 Address, UINT8 Data) = 0;
    virtual bool PPURead(UINT16 Address, UINT8 &Data) = 0;
    virtual bool PPUWrite(UINT16 Address, UINT8 Data) = 0;
};

class Mapper000 : public Mapper
{
public:
    Mapper000(std::vector<UINT8> &PRGROM, std::vector<UINT8> &CHRMemory);
    Mapper000(std::vector<UINT8>& PRGROM, std::vector<UINT8>& CHRMemory, bool CHRWritable);

    bool CPURead(UINT16 Address, UINT8 &Data) override;
    bool CPUWrite(UINT16 Address, UINT8 Data) override;
    bool PPURead(UINT16 Address, UINT8 &Data) override;
    bool PPUWrite(UINT16 Address, UINT8 Data) override;

private:
    std::vector<UINT8> &m_PRGROM;
    std::vector<UINT8> &m_CHRMemory;
    bool m_CHRWritable = false;
};