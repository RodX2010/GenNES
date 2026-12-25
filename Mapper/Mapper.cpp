#include "Mapper.h"

Mapper000::Mapper000(std::vector<UINT8>& PRGROM, std::vector<UINT8>& CHRMemory) : m_PRGROM(PRGROM), m_CHRMemory(CHRMemory), m_CHRWritable(true)
{

}

Mapper000::Mapper000(std::vector<UINT8>& PRGROM, std::vector<UINT8>& CHRMemory, bool CHRWritable) : m_PRGROM(PRGROM), m_CHRMemory(CHRMemory), m_CHRWritable(CHRWritable)
{

}

bool Mapper000::CPURead(UINT16 Address, UINT8& Data)
{
	if (Address >= 0x8000)
	{
		UINT16 Mask = 0;
		if (m_PRGROM.size() == 0x4000)
			Mask = 0x3FFF;
		else
			Mask = 0x7FFF;

		Data = m_PRGROM.at(Address & Mask);
		return true;
	}

	return false;
}

bool Mapper000::CPUWrite(UINT16 Address, UINT8 Data)
{
	//Writes to the PRGROM are ignored
	if (Address >= 0x8000)
		return true;

	return false;
}

bool Mapper000::PPURead(UINT16 Address, UINT8& Data)
{
	if (Address <= 0x1FFF)
	{
		Data = m_CHRMemory.at(Address);
		return true;
	}

	return false;
}

bool Mapper000::PPUWrite(UINT16 Address, UINT8 Data)
{
	if (Address <= 0x1FFF)
	{
		if (m_CHRWritable == true)
			m_CHRMemory.at(Address) = Data;

		return true;
	}

	return false;
}
