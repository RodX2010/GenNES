#include "CPU6502.h"
#include "../Bus/Bus.h"

void CPU6502::ConnectBus(Bus* pBus)
{
	m_pBus = pBus;
}

void CPU6502::Reset()
{
    m_A = 0;
    m_X = 0;
    m_Y = 0;
    m_SP = 0xFD;
    m_Status = I | U;

    UINT8 Low = Read(0xFFFC);
    UINT8 High = Read(0xFFFD);
    m_PC = (static_cast<UINT16>(High) << 8) | Low;
    m_Cycles = 8;
}

void CPU6502::Clock()
{
    if (m_Cycles == 0)
    {
        m_Opcode = Fetch();
        m_pCurrentInstruction = &m_Instructions[m_Opcode];

        m_Cycles = m_pCurrentInstruction->Cycles;

        if (m_pCurrentInstruction->AddressMode == nullptr ||m_pCurrentInstruction->Operate == nullptr)
        {
            __debugbreak();
        }

        UINT8 AdditionalCycle1 = (this->*m_pCurrentInstruction->AddressMode)();
        UINT8 AdditionalCycle2 = (this->*m_pCurrentInstruction->Operate)();

        m_Cycles += AdditionalCycle1 & AdditionalCycle2;
    }

    --m_Cycles;
    ++m_ClockCount;
}

void CPU6502::IRQ()
{
    if (GetFlag(I))
        return;

    Push(static_cast<UINT8>(m_PC >> 8));
    Push(static_cast<UINT8>(m_PC & 0xFF));

    SetFlag(B, false);
    SetFlag(U, true);

    Push(m_Status);

    SetFlag(I, true);

    UINT8 Low = Read(0xFFFE);
    UINT8 High = Read(0xFFFF);

    m_PC = (static_cast<UINT16>(High) << 8) | Low;

    m_Cycles = 7;
}

void CPU6502::NMI()
{
    Push(static_cast<UINT8>(m_PC >> 8));
    Push(static_cast<UINT8>(m_PC & 0xFF));

    SetFlag(B, false);
    SetFlag(U, true);

    Push(m_Status);

    SetFlag(I, true);

    UINT8 Low = Read(0xFFFA);
    UINT8 High = Read(0xFFFB);

    m_PC = (static_cast<UINT16>(High) << 8) | Low;

    m_Cycles = 8;
}

bool CPU6502::Complete()
{
    return m_Cycles == 0;
}

UINT8 CPU6502::Read(UINT16 Address)
{
	return m_pBus->CPURead(Address);
}

void CPU6502::Write(UINT16 Address, UINT8 Data)
{
    return m_pBus->CPUWrite(Address, Data);
}

UINT8 CPU6502::Fetch()
{
	return Read(m_PC++);
}

bool CPU6502::GetFlag(StatusFlag Flag)
{
	return (m_Status & Flag) != 0;
}

void CPU6502::SetFlag(StatusFlag Flag, bool Value)
{
    if (Value)
        m_Status |= Flag;
    else
        m_Status &= ~Flag;
}

void CPU6502::Push(UINT8 Data)
{
    Write(0x100 + m_SP, Data);
    --m_SP;
}

UINT8 CPU6502::Pull()
{
    ++m_SP;
    return Read(0x100 + m_SP);
}

void CPU6502::InitializeInstructions()
{
    for (auto& Instruction : m_Instructions)
    {
        Instruction.Name = "???";
        Instruction.Operate = nullptr;
        Instruction.AddressMode = &CPU6502::IMP;
        Instruction.Cycles = 0;
    }

    auto SetInstruction = [this]( UINT8 Opcode, const char* Name, UINT8 (CPU6502::*Operate)(), UINT8 (CPU6502::*AddressMode)(), UINT8 Cycles)
    {
        m_Instructions[Opcode] =
        {
            Name,
            Operate,
            AddressMode,
            Cycles
        };
    };

    SetInstruction(0xA9, "LDA", &CPU6502::LDA, &CPU6502::IMM, 2);
    SetInstruction(0xA5, "LDA", &CPU6502::LDA, &CPU6502::ZP0, 3);
    SetInstruction(0xB5, "LDA", &CPU6502::LDA, &CPU6502::ZPX, 4);
    SetInstruction(0xAD, "LDA", &CPU6502::LDA, &CPU6502::ABS, 4);
    SetInstruction(0xBD, "LDA", &CPU6502::LDA, &CPU6502::ABX, 4);
    SetInstruction(0xB9, "LDA", &CPU6502::LDA, &CPU6502::ABY, 4);
    SetInstruction(0xA1, "LDA", &CPU6502::LDA, &CPU6502::IZX, 6);
    SetInstruction(0xB1, "LDA", &CPU6502::LDA, &CPU6502::IZY, 5);
    SetInstruction(0xA2, "LDX", &CPU6502::LDX, &CPU6502::IMM, 2);
    SetInstruction(0xA6, "LDX", &CPU6502::LDX, &CPU6502::ZP0, 3);
    SetInstruction(0xB6, "LDX", &CPU6502::LDX, &CPU6502::ZPY, 4);
    SetInstruction(0xAE, "LDX", &CPU6502::LDX, &CPU6502::ABS, 4);
    SetInstruction(0xBE, "LDX", &CPU6502::LDX, &CPU6502::ABY, 4);
    SetInstruction(0xA0, "LDY", &CPU6502::LDY, &CPU6502::IMM, 2);
    SetInstruction(0xA4, "LDY", &CPU6502::LDY, &CPU6502::ZP0, 3);
    SetInstruction(0xB4, "LDY", &CPU6502::LDY, &CPU6502::ZPX, 4);
    SetInstruction(0xAC, "LDY", &CPU6502::LDY, &CPU6502::ABS, 4);
    SetInstruction(0xBC, "LDY", &CPU6502::LDY, &CPU6502::ABX, 4);
    SetInstruction(0x85, "STA", &CPU6502::STA, &CPU6502::ZP0, 3);
    SetInstruction(0x95, "STA", &CPU6502::STA, &CPU6502::ZPX, 4);
    SetInstruction(0x8D, "STA", &CPU6502::STA, &CPU6502::ABS, 4);
    SetInstruction(0x9D, "STA", &CPU6502::STA, &CPU6502::ABX, 5);
    SetInstruction(0x99, "STA", &CPU6502::STA, &CPU6502::ABY, 5);
    SetInstruction(0x81, "STA", &CPU6502::STA, &CPU6502::IZX, 6);
    SetInstruction(0x91, "STA", &CPU6502::STA, &CPU6502::IZY, 6);
    SetInstruction(0x86, "STX", &CPU6502::STX, &CPU6502::ZP0, 3);
    SetInstruction(0x96, "STX", &CPU6502::STX, &CPU6502::ZPY, 4);
    SetInstruction(0x8E, "STX", &CPU6502::STX, &CPU6502::ABS, 4);
    SetInstruction(0x84, "STY", &CPU6502::STY, &CPU6502::ZP0, 3);
    SetInstruction(0x94, "STY", &CPU6502::STY, &CPU6502::ZPX, 4);
    SetInstruction(0x8C, "STY", &CPU6502::STY, &CPU6502::ABS, 4);
    SetInstruction(0xAA, "TAX", &CPU6502::TAX, &CPU6502::IMP, 2);
    SetInstruction(0xA8, "TAY", &CPU6502::TAY, &CPU6502::IMP, 2);
    SetInstruction(0x8A, "TXA", &CPU6502::TXA, &CPU6502::IMP, 2);
    SetInstruction(0x98, "TYA", &CPU6502::TYA, &CPU6502::IMP, 2);
    SetInstruction(0xBA, "TSX", &CPU6502::TSX, &CPU6502::IMP, 2);
    SetInstruction(0x9A, "TXS", &CPU6502::TXS, &CPU6502::IMP, 2);
    SetInstruction(0x48, "PHA", &CPU6502::PHA, &CPU6502::IMP, 3);
    SetInstruction(0x68, "PLA", &CPU6502::PLA, &CPU6502::IMP, 4);
    SetInstruction(0x08, "PHP", &CPU6502::PHP, &CPU6502::IMP, 3);
    SetInstruction(0x28, "PLP", &CPU6502::PLP, &CPU6502::IMP, 4);
    SetInstruction(0x29, "AND", &CPU6502::AND, &CPU6502::IMM, 2);
    SetInstruction(0x25, "AND", &CPU6502::AND, &CPU6502::ZP0, 3);
    SetInstruction(0x35, "AND", &CPU6502::AND, &CPU6502::ZPX, 4);
    SetInstruction(0x2D, "AND", &CPU6502::AND, &CPU6502::ABS, 4);
    SetInstruction(0x3D, "AND", &CPU6502::AND, &CPU6502::ABX, 4);
    SetInstruction(0x39, "AND", &CPU6502::AND, &CPU6502::ABY, 4);
    SetInstruction(0x21, "AND", &CPU6502::AND, &CPU6502::IZX, 6);
    SetInstruction(0x31, "AND", &CPU6502::AND, &CPU6502::IZY, 5);
    SetInstruction(0x09, "ORA", &CPU6502::ORA, &CPU6502::IMM, 2);
    SetInstruction(0x05, "ORA", &CPU6502::ORA, &CPU6502::ZP0, 3);
    SetInstruction(0x15, "ORA", &CPU6502::ORA, &CPU6502::ZPX, 4);
    SetInstruction(0x0D, "ORA", &CPU6502::ORA, &CPU6502::ABS, 4);
    SetInstruction(0x1D, "ORA", &CPU6502::ORA, &CPU6502::ABX, 4);
    SetInstruction(0x19, "ORA", &CPU6502::ORA, &CPU6502::ABY, 4);
    SetInstruction(0x01, "ORA", &CPU6502::ORA, &CPU6502::IZX, 6);
    SetInstruction(0x11, "ORA", &CPU6502::ORA, &CPU6502::IZY, 5);
    SetInstruction(0x49, "EOR", &CPU6502::EOR, &CPU6502::IMM, 2);
    SetInstruction(0x45, "EOR", &CPU6502::EOR, &CPU6502::ZP0, 3);
    SetInstruction(0x55, "EOR", &CPU6502::EOR, &CPU6502::ZPX, 4);
    SetInstruction(0x4D, "EOR", &CPU6502::EOR, &CPU6502::ABS, 4);
    SetInstruction(0x5D, "EOR", &CPU6502::EOR, &CPU6502::ABX, 4);
    SetInstruction(0x59, "EOR", &CPU6502::EOR, &CPU6502::ABY, 4);
    SetInstruction(0x41, "EOR", &CPU6502::EOR, &CPU6502::IZX, 6);
    SetInstruction(0x51, "EOR", &CPU6502::EOR, &CPU6502::IZY, 5);
    SetInstruction(0x69, "ADC", &CPU6502::ADC, &CPU6502::IMM, 2);
    SetInstruction(0x65, "ADC", &CPU6502::ADC, &CPU6502::ZP0, 3);
    SetInstruction(0x75, "ADC", &CPU6502::ADC, &CPU6502::ZPX, 4);
    SetInstruction(0x6D, "ADC", &CPU6502::ADC, &CPU6502::ABS, 4);
    SetInstruction(0x7D, "ADC", &CPU6502::ADC, &CPU6502::ABX, 4);
    SetInstruction(0x79, "ADC", &CPU6502::ADC, &CPU6502::ABY, 4);
    SetInstruction(0x61, "ADC", &CPU6502::ADC, &CPU6502::IZX, 6);
    SetInstruction(0x71, "ADC", &CPU6502::ADC, &CPU6502::IZY, 5);
    SetInstruction(0xE9, "SBC", &CPU6502::SBC, &CPU6502::IMM, 2);
    SetInstruction(0xE5, "SBC", &CPU6502::SBC, &CPU6502::ZP0, 3);
    SetInstruction(0xF5, "SBC", &CPU6502::SBC, &CPU6502::ZPX, 4);
    SetInstruction(0xED, "SBC", &CPU6502::SBC, &CPU6502::ABS, 4);
    SetInstruction(0xFD, "SBC", &CPU6502::SBC, &CPU6502::ABX, 4);
    SetInstruction(0xF9, "SBC", &CPU6502::SBC, &CPU6502::ABY, 4);
    SetInstruction(0xE1, "SBC", &CPU6502::SBC, &CPU6502::IZX, 6);
    SetInstruction(0xF1, "SBC", &CPU6502::SBC, &CPU6502::IZY, 5);
    SetInstruction(0xC9, "CMP", &CPU6502::CMP, &CPU6502::IMM, 2);
    SetInstruction(0xC5, "CMP", &CPU6502::CMP, &CPU6502::ZP0, 3);
    SetInstruction(0xD5, "CMP", &CPU6502::CMP, &CPU6502::ZPX, 4);
    SetInstruction(0xCD, "CMP", &CPU6502::CMP, &CPU6502::ABS, 4);
    SetInstruction(0xDD, "CMP", &CPU6502::CMP, &CPU6502::ABX, 4);
    SetInstruction(0xD9, "CMP", &CPU6502::CMP, &CPU6502::ABY, 4);
    SetInstruction(0xC1, "CMP", &CPU6502::CMP, &CPU6502::IZX, 6);
    SetInstruction(0xD1, "CMP", &CPU6502::CMP, &CPU6502::IZY, 5);
    SetInstruction(0xE0, "CPX", &CPU6502::CPX, &CPU6502::IMM, 2);
    SetInstruction(0xE4, "CPX", &CPU6502::CPX, &CPU6502::ZP0, 3);
    SetInstruction(0xEC, "CPX", &CPU6502::CPX, &CPU6502::ABS, 4);
    SetInstruction(0xC0, "CPY", &CPU6502::CPY, &CPU6502::IMM, 2);
    SetInstruction(0xC4, "CPY", &CPU6502::CPY, &CPU6502::ZP0, 3);
    SetInstruction(0xCC, "CPY", &CPU6502::CPY, &CPU6502::ABS, 4);
    SetInstruction(0x24, "BIT", &CPU6502::BIT, &CPU6502::ZP0, 3);
    SetInstruction(0x2C, "BIT", &CPU6502::BIT, &CPU6502::ABS, 4);
    SetInstruction(0xE6, "INC", &CPU6502::INC, &CPU6502::ZP0, 5);
    SetInstruction(0xF6, "INC", &CPU6502::INC, &CPU6502::ZPX, 6);
    SetInstruction(0xEE, "INC", &CPU6502::INC, &CPU6502::ABS, 6);
    SetInstruction(0xFE, "INC", &CPU6502::INC, &CPU6502::ABX, 7);
    SetInstruction(0xE8, "INX", &CPU6502::INX, &CPU6502::IMP, 2);
    SetInstruction(0xC8, "INY", &CPU6502::INY, &CPU6502::IMP, 2);
    SetInstruction(0xC6, "DEC", &CPU6502::DEC, &CPU6502::ZP0, 5);
    SetInstruction(0xD6, "DEC", &CPU6502::DEC, &CPU6502::ZPX, 6);
    SetInstruction(0xCE, "DEC", &CPU6502::DEC, &CPU6502::ABS, 6);
    SetInstruction(0xDE, "DEC", &CPU6502::DEC, &CPU6502::ABX, 7);
    SetInstruction(0xCA, "DEX", &CPU6502::DEX, &CPU6502::IMP, 2);
    SetInstruction(0x88, "DEY", &CPU6502::DEY, &CPU6502::IMP, 2);
    SetInstruction(0x0A, "ASL", &CPU6502::ASL, &CPU6502::ACC, 2);
    SetInstruction(0x06, "ASL", &CPU6502::ASL, &CPU6502::ZP0, 5);
    SetInstruction(0x16, "ASL", &CPU6502::ASL, &CPU6502::ZPX, 6);
    SetInstruction(0x0E, "ASL", &CPU6502::ASL, &CPU6502::ABS, 6);
    SetInstruction(0x1E, "ASL", &CPU6502::ASL, &CPU6502::ABX, 7);
    SetInstruction(0x4A, "LSR", &CPU6502::LSR, &CPU6502::ACC, 2);
    SetInstruction(0x46, "LSR", &CPU6502::LSR, &CPU6502::ZP0, 5);
    SetInstruction(0x56, "LSR", &CPU6502::LSR, &CPU6502::ZPX, 6);
    SetInstruction(0x4E, "LSR", &CPU6502::LSR, &CPU6502::ABS, 6);
    SetInstruction(0x5E, "LSR", &CPU6502::LSR, &CPU6502::ABX, 7);
    SetInstruction(0x2A, "ROL", &CPU6502::ROL, &CPU6502::ACC, 2);
    SetInstruction(0x26, "ROL", &CPU6502::ROL, &CPU6502::ZP0, 5);
    SetInstruction(0x36, "ROL", &CPU6502::ROL, &CPU6502::ZPX, 6);
    SetInstruction(0x2E, "ROL", &CPU6502::ROL, &CPU6502::ABS, 6);
    SetInstruction(0x3E, "ROL", &CPU6502::ROL, &CPU6502::ABX, 7);
    SetInstruction(0x6A, "ROR", &CPU6502::ROR, &CPU6502::ACC, 2);
    SetInstruction(0x66, "ROR", &CPU6502::ROR, &CPU6502::ZP0, 5);
    SetInstruction(0x76, "ROR", &CPU6502::ROR, &CPU6502::ZPX, 6);
    SetInstruction(0x6E, "ROR", &CPU6502::ROR, &CPU6502::ABS, 6);
    SetInstruction(0x7E, "ROR", &CPU6502::ROR, &CPU6502::ABX, 7);
    SetInstruction(0x90, "BCC", &CPU6502::BCC, &CPU6502::REL, 2);
    SetInstruction(0xB0, "BCS", &CPU6502::BCS, &CPU6502::REL, 2);
    SetInstruction(0xF0, "BEQ", &CPU6502::BEQ, &CPU6502::REL, 2);
    SetInstruction(0x30, "BMI", &CPU6502::BMI, &CPU6502::REL, 2);
    SetInstruction(0xD0, "BNE", &CPU6502::BNE, &CPU6502::REL, 2);
    SetInstruction(0x10, "BPL", &CPU6502::BPL, &CPU6502::REL, 2);
    SetInstruction(0x50, "BVC", &CPU6502::BVC, &CPU6502::REL, 2);
    SetInstruction(0x70, "BVS", &CPU6502::BVS, &CPU6502::REL, 2);
    SetInstruction(0x4C, "JMP", &CPU6502::JMP, &CPU6502::ABS, 3);
    SetInstruction(0x6C, "JMP", &CPU6502::JMP, &CPU6502::IND, 5);
    SetInstruction(0x20, "JSR", &CPU6502::JSR, &CPU6502::ABS, 6);
    SetInstruction(0x60, "RTS", &CPU6502::RTS, &CPU6502::IMP, 6);
    SetInstruction(0x40, "RTI", &CPU6502::RTI, &CPU6502::IMP, 6);
    SetInstruction(0x00, "BRK", &CPU6502::BRK, &CPU6502::IMM, 7);
    SetInstruction(0x18, "CLC", &CPU6502::CLC, &CPU6502::IMP, 2);
    SetInstruction(0x38, "SEC", &CPU6502::SEC, &CPU6502::IMP, 2);
    SetInstruction(0x58, "CLI", &CPU6502::CLI, &CPU6502::IMP, 2);
    SetInstruction(0x78, "SEI", &CPU6502::SEI, &CPU6502::IMP, 2);
    SetInstruction(0xB8, "CLV", &CPU6502::CLV, &CPU6502::IMP, 2);
    SetInstruction(0xD8, "CLD", &CPU6502::CLD, &CPU6502::IMP, 2);
    SetInstruction(0xF8, "SED", &CPU6502::SED, &CPU6502::IMP, 2);
    SetInstruction(0xEA, "NOP", &CPU6502::NOP, &CPU6502::IMP, 2);
    SetInstruction(0xD2, "XXX", &CPU6502::XXX, &CPU6502::IMP, 2);
    SetInstruction(0x5F, "XXX", &CPU6502::XXX, &CPU6502::IMP, 2);
    SetInstruction(0x9E, "XXX", &CPU6502::XXX, &CPU6502::IMP, 2);
    SetInstruction(0xC7, "XXX", &CPU6502::XXX, &CPU6502::IMP, 2);
}

UINT8 CPU6502::LDA()
{
    m_A = FetchData();

    SetFlag(Z, m_A == 0);
    SetFlag(N, (m_A & 0x80) != 0);

    return 1;
}

UINT8 CPU6502::LDX()
{
    m_X = FetchData();

    SetFlag(Z, m_X == 0);
    SetFlag(N, (m_X & 0x80) != 0);

    return 1;
}

UINT8 CPU6502::LDY()
{
    m_Y = FetchData();

    SetFlag(Z, m_Y == 0);
    SetFlag(N, (m_Y & 0x80) != 0);

    return 1;
}

UINT8 CPU6502::STA()
{
    Write(m_AddressAbsolute, m_A);
    return 0;
}

UINT8 CPU6502::STX()
{
    Write(m_AddressAbsolute, m_X);
    return 0;
}

UINT8 CPU6502::STY()
{
    Write(m_AddressAbsolute, m_Y);
    return 0;
}

UINT8 CPU6502::TAX()
{
    m_X = m_A;

    SetFlag(Z, m_X == 0);
    SetFlag(N, (m_X & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::TAY()
{
    m_Y = m_A;

    SetFlag(Z, m_Y == 0);
    SetFlag(N, (m_Y & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::TXA()
{
    m_A = m_X;

    SetFlag(Z, m_A == 0);
    SetFlag(N, (m_A & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::TYA()
{
    m_A = m_Y;

    SetFlag(Z, m_A == 0);
    SetFlag(N, (m_A & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::TSX()
{
    m_X = m_SP;

    SetFlag(Z, m_X == 0);
    SetFlag(N, (m_X & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::TXS()
{
    m_SP = m_X;
    return 0;
}

UINT8 CPU6502::PHA()
{
    Push(m_A);
    return 0;
}

UINT8 CPU6502::PLA()
{
    m_A = Pull();

    SetFlag(Z, m_A == 0);
    SetFlag(N, (m_A & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::PHP()
{
    Push(m_Status | B | U);
    return 0;
}

UINT8 CPU6502::PLP()
{
    m_Status = Pull();

    SetFlag(B, false);
    SetFlag(U, true);

    return 0;
}

UINT8 CPU6502::ADC()
{
    UINT16 A = m_A;
    UINT16 Value = FetchData();

    UINT16 Result = A + Value + GetFlag(C);

    SetFlag(C, Result > 0xFF);
    SetFlag(Z, (Result & 0xFF) == 0);
    SetFlag(V, (~(A ^ Value) & (A ^ Result) & 0x80) != 0);
    SetFlag(N, (Result & 0x80) != 0);

    m_A = static_cast<UINT8>(Result);

    return 1;
}

UINT8 CPU6502::SBC()
{
    UINT16 A = m_A;
    UINT16 Value = FetchData();

    UINT16 InvertedValue = Value ^ 0x00FF;
    UINT16 Result = A + InvertedValue + GetFlag(C);

    SetFlag(C, Result > 0xFF);
    SetFlag(Z, (Result & 0xFF) == 0);
    SetFlag(V, ((A ^ Result) & (A ^ InvertedValue) & 0x80) != 0);
    SetFlag(N, (Result & 0x80) != 0);

    m_A = static_cast<UINT8>(Result);

    return 1;
}

UINT8 CPU6502::AND()
{
    m_A &= FetchData();

    SetFlag(Z, m_A == 0);
    SetFlag(N, (m_A & 0x80) != 0);

    return 1;
}

UINT8 CPU6502::ORA()
{
    m_A |= FetchData();

    SetFlag(Z, m_A == 0);
    SetFlag(N, (m_A & 0x80) != 0);

    return 1;
}

UINT8 CPU6502::EOR()
{
    m_A ^= FetchData();

    SetFlag(Z, m_A == 0);
    SetFlag(N, (m_A & 0x80) != 0);

    return 1;
}

UINT8 CPU6502::CMP()
{
    UINT16 Value = FetchData();
    UINT16 Result = static_cast<UINT16>(m_A) - Value;

    SetFlag(C, m_A >= Value);
    SetFlag(Z, static_cast<UINT8>(Result) == 0);
    SetFlag(N, (Result & 0x80) != 0);

    return 1;
}

UINT8 CPU6502::CPX()
{
    UINT16 Value = FetchData();
    UINT16 Result = static_cast<UINT16>(m_X) - Value;

    SetFlag(C, m_X >= Value);
    SetFlag(Z, static_cast<UINT8>(Result) == 0);
    SetFlag(N, (Result & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::CPY()
{
    UINT16 Value = FetchData();
    UINT16 Result = static_cast<UINT16>(m_Y) - Value;

    SetFlag(C, m_Y >= Value);
    SetFlag(Z, static_cast<UINT8>(Result) == 0);
    SetFlag(N, (Result & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::BIT()
{
    UINT8 Value = FetchData();

    SetFlag(Z, (m_A & Value) == 0);
    SetFlag(N, (Value & 0x80) != 0);
    SetFlag(V, (Value & 0x40) != 0);

    return 0;
}

UINT8 CPU6502::INC()
{
    UINT8 Value = FetchData() + 1;

    Write(m_AddressAbsolute, Value);

    SetFlag(Z, Value == 0);
    SetFlag(N, (Value & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::INX()
{
    ++m_X;

    SetFlag(Z, m_X == 0);
    SetFlag(N, (m_X & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::INY()
{
    ++m_Y;

    SetFlag(Z, m_Y == 0);
    SetFlag(N, (m_Y & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::DEC()
{
    UINT8 Value = FetchData() - 1;

    Write(m_AddressAbsolute, Value);

    SetFlag(Z, Value == 0);
    SetFlag(N, (Value & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::DEX()
{
    --m_X;

    SetFlag(Z, m_X == 0);
    SetFlag(N, (m_X & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::DEY()
{
    --m_Y;

    SetFlag(Z, m_Y == 0);
    SetFlag(N, (m_Y & 0x80) != 0);

    return 0;
}

UINT8 CPU6502::ASL()
{
    UINT16 Result = static_cast<UINT16>(FetchData()) << 1;

    SetFlag(C, (Result & 0xFF00) != 0);
    SetFlag(Z, (Result & 0xFF) == 0);
    SetFlag(N, (Result & 0x80) != 0);

    if (m_pCurrentInstruction->AddressMode == &CPU6502::ACC)
        m_A = static_cast<UINT8>(Result);
    else
        Write(m_AddressAbsolute, static_cast<UINT8>(Result));

    return 0;
}

UINT8 CPU6502::LSR()
{
    UINT8 Value = FetchData();

    SetFlag(C, (Value & 1) != 0);

    Value >>= 1;

    SetFlag(Z, Value == 0);
    SetFlag(N, false);

    if (m_pCurrentInstruction->AddressMode == &CPU6502::ACC)
        m_A = Value;
    else
        Write(m_AddressAbsolute, Value);

    return 0;
}

UINT8 CPU6502::ROL()
{
    UINT16 Value = FetchData();
    UINT16 Result = (Value << 1) | GetFlag(C);

    SetFlag(C, (Result & 0xFF00) != 0);
    SetFlag(Z, (Result & 0xFF) == 0);
    SetFlag(N, (Result & 0x80) != 0);

    if (m_pCurrentInstruction->AddressMode == &CPU6502::ACC)
        m_A = static_cast<UINT8>(Result);
    else
        Write(m_AddressAbsolute, static_cast<UINT8>(Result));

    return 0;
}

UINT8 CPU6502::ROR()
{
    UINT8 Value = FetchData();
    UINT8 Result = (Value >> 1) | (GetFlag(C) << 7);

    SetFlag(C, (Value & 1) != 0);
    SetFlag(Z, Result == 0);
    SetFlag(N, (Result & 0x80) != 0);

    if (m_pCurrentInstruction->AddressMode == &CPU6502::ACC)
        m_A = Result;
    else
        Write(m_AddressAbsolute, Result);

    return 0;
}

UINT8 CPU6502::BCC()
{
    if (!GetFlag(C))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU6502::BCS()
{
    if (GetFlag(C))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU6502::BEQ()
{
    if (GetFlag(Z))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU6502::BMI()
{
    if (GetFlag(N))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU6502::BNE()
{
    if (!GetFlag(Z))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU6502::BPL()
{
    if (!GetFlag(N))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU6502::BVC()
{
    if (!GetFlag(V))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU6502::BVS()
{
    if (GetFlag(V))
    {
        ++m_Cycles;
        m_AddressAbsolute = m_PC + m_AddressRelative;
        if ((m_AddressAbsolute & 0xFF00) != (m_PC & 0xFF00))
            ++m_Cycles;
        m_PC = m_AddressAbsolute;
    }

    return 0;
}

UINT8 CPU6502::JMP()
{
    m_PC = m_AddressAbsolute;
    return 0;
}

UINT8 CPU6502::JSR()
{
    --m_PC;

    Push(static_cast<UINT8>(m_PC >> 8));
    Push(static_cast<UINT8>(m_PC & 0xFF));

    m_PC = m_AddressAbsolute;

    return 0;
}

UINT8 CPU6502::RTS()
{
    UINT16 Low = Pull();
    UINT16 High = Pull();

    m_PC = ((High << 8) | Low) + 1;

    return 0;
}

UINT8 CPU6502::RTI()
{
    m_Status = Pull();

    SetFlag(B, false);
    SetFlag(U, true);

    UINT16 Low = Pull();
    UINT16 High = Pull();

    m_PC = (High << 8) | Low;

    return 0;
}

UINT8 CPU6502::BRK()
{
    ++m_PC;

    Push(static_cast<UINT8>(m_PC >> 8));
    Push(static_cast<UINT8>(m_PC & 0xFF));

    Push(m_Status | B | U);

    SetFlag(I, true);

    UINT16 Low = Read(0xFFFE);
    UINT16 High = Read(0xFFFF);

    m_PC = (High << 8) | Low;

    return 0;
}

UINT8 CPU6502::CLC()
{
    SetFlag(C, false);
    return 0;
}

UINT8 CPU6502::SEC()
{
    SetFlag(C, true);
    return 0;
}

UINT8 CPU6502::CLI()
{
    SetFlag(I, false);
    return 0;
}

UINT8 CPU6502::SEI()
{
    SetFlag(I, true);
    return 0;
}

UINT8 CPU6502::CLD()
{
    SetFlag(D, false);
    return 0;
}

UINT8 CPU6502::SED()
{
    SetFlag(D, true);
    return 0;
}

UINT8 CPU6502::CLV()
{
    SetFlag(V, false);
    return 0;
}

UINT8 CPU6502::NOP()
{
    return 0;
}

UINT8 CPU6502::XXX()
{
    return 0;
}

void CPU6502::DebugTrace()
{ 
    printf(
        "PC:%04X OP:%02X A:%02X X:%02X Y:%02X P:%02X SP:%02X CYC:%llu\n",
        m_PC,
        Read(m_PC),
        m_A,
        m_X,
        m_Y,
        m_Status,
        m_SP,
        m_ClockCount
    );
}

UINT8 CPU6502::FetchData()
{
    if (m_pCurrentInstruction->AddressMode != &CPU6502::IMP && m_pCurrentInstruction->AddressMode != &CPU6502::ACC)
        m_Fetched = Read(m_AddressAbsolute);

    return m_Fetched;
}

UINT8 CPU6502::IMP()
{
    m_Fetched = m_A;
    return 0;
}

UINT8 CPU6502::ACC()
{
    m_Fetched = m_A;
    return 0;
}

UINT8 CPU6502::IMM()
{
    m_AddressAbsolute = m_PC++;
    return 0;
}

UINT8 CPU6502::ZP0()
{
    m_AddressAbsolute = Read(m_PC++);
    return 0;
}

UINT8 CPU6502::ZPX()
{
    m_AddressAbsolute = (Read(m_PC++) + m_X) & 0xFF;
    return 0;
}

UINT8 CPU6502::ZPY()
{
    m_AddressAbsolute = (Read(m_PC++) + m_Y) & 0xFF;
    return 0;
}

UINT8 CPU6502::REL()
{
    m_AddressRelative = Read(m_PC++);

    if (m_AddressRelative & 0x80)
        m_AddressRelative |= 0xFF00;

    return 0;
}

UINT8 CPU6502::ABS()
{
    UINT16 Low = Read(m_PC++);
    UINT16 High = Read(m_PC++);

    m_AddressAbsolute = (High << 8) | Low;

    return 0;
}

UINT8 CPU6502::ABX()
{
    UINT16 Low = Read(m_PC++);
    UINT16 High = Read(m_PC++);

    m_AddressAbsolute = ((High << 8) | Low) + m_X;

    return (m_AddressAbsolute & 0xFF00) != (High << 8);
}

UINT8 CPU6502::ABY()
{
    UINT16 Low = Read(m_PC++);
    UINT16 High = Read(m_PC++);

    m_AddressAbsolute = ((High << 8) | Low) + m_Y;

    return (m_AddressAbsolute & 0xFF00) != (High << 8);
}

UINT8 CPU6502::IND()
{
    UINT16 PointerLow = Read(m_PC++);
    UINT16 PointerHigh = Read(m_PC++);

    UINT16 Pointer = (PointerHigh << 8) | PointerLow;

    if (PointerLow == 0x00FF)
    {
        UINT8 Low = Read(Pointer);
        UINT8 High = Read(Pointer & 0xFF00);

        m_AddressAbsolute = (High << 8) | Low;
    }
    else
    {
        UINT8 Low = Read(Pointer);
        UINT8 High = Read(Pointer + 1);

        m_AddressAbsolute = (High << 8) | Low;
    }

    return 0;
}

UINT8 CPU6502::IZX()
{
    UINT8 Pointer = static_cast<UINT8>(Read(m_PC++) + m_X);

    UINT8 Low = Read(Pointer);
    UINT8 High = Read(static_cast<UINT8>(Pointer + 1));

    m_AddressAbsolute = (High << 8) | Low;

    return 0;
}

UINT8 CPU6502::IZY()
{
    UINT8 Pointer = Read(m_PC++);

    UINT16 Low = Read(Pointer);
    UINT16 High = Read(static_cast<UINT8>(Pointer + 1));

    UINT16 BaseAddress = (High << 8) | Low;

    m_AddressAbsolute = BaseAddress + m_Y;

    return (m_AddressAbsolute & 0xFF00) != (BaseAddress & 0xFF00);
}
