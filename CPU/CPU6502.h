#pragma once
#include <Windows.h>

class Bus;

enum StatusFlag : UINT8
{
    C = (1 << 0), // Carry
    Z = (1 << 1), // Zero
    I = (1 << 2), // Interrupt Disable
    D = (1 << 3), // Decimal Mode
    B = (1 << 4), // Break
    U = (1 << 5), // Unused
    V = (1 << 6), // Overflow
    N = (1 << 7)  // Negative
};

class CPU6502
{
public:
    CPU6502()
    {
        InitializeInstructions();
    }

    void ConnectBus(Bus *pBus);
    void Reset();
    void Clock();
    void IRQ();
    void NMI();
    bool Complete();
    void DebugTrace();
    void SetPC(UINT16 Address)
    {
        m_PC = Address;
    }

private:
    Bus *m_pBus = nullptr;

    // Registers
    UINT8 m_A = 0x00;
    UINT8 m_X = 0x00;
    UINT8 m_Y = 0x00;
    UINT8 m_SP = 0x00;

    UINT16 m_PC = 0x0000;
    UINT8 m_Status = 0x00;

    // Execution state
    UINT8 m_Opcode = 0x00;
    UINT8 m_Cycles = 0x00;

    UINT64 m_ClockCount = 0;

    UINT8 Read(UINT16 Address);
    void Write(UINT16 Address, UINT8 Data);
    UINT8 Fetch();
    bool GetFlag(StatusFlag Flag);
    void SetFlag(StatusFlag Flag, bool Value);
    void Push(UINT8 Data);
    UINT8 Pull();
    void InitializeInstructions();



    struct Instruction
    {
        const char* Name;
        UINT8 (CPU6502::*Operate)();
        UINT8 (CPU6502::*AddressMode)();
        UINT8 Cycles;
    };

    Instruction m_Instructions[256]{};

    UINT8 FetchData();

    UINT8 IMP();
    UINT8 ACC();
    UINT8 IMM();
    UINT8 ZP0();
    UINT8 ZPX();
    UINT8 ZPY();
    UINT8 REL();
    UINT8 ABS();
    UINT8 ABX();
    UINT8 ABY();
    UINT8 IND();
    UINT8 IZX();
    UINT8 IZY();
    UINT8 LDA();
    UINT8 LDX();
    UINT8 LDY();
    UINT8 STA();
    UINT8 STX();
    UINT8 STY();
    UINT8 TAX();
    UINT8 TAY();
    UINT8 TXA();
    UINT8 TYA();
    UINT8 TSX();
    UINT8 TXS();
    UINT8 PHA();
    UINT8 PLA();
    UINT8 PHP();
    UINT8 PLP();
    UINT8 ADC();
    UINT8 SBC();
    UINT8 AND();
    UINT8 ORA();
    UINT8 EOR();
    UINT8 CMP();
    UINT8 CPX();
    UINT8 CPY();
    UINT8 BIT();
    UINT8 INC();
    UINT8 INX();
    UINT8 INY();
    UINT8 DEC();
    UINT8 DEX();
    UINT8 DEY();
    UINT8 ASL();
    UINT8 LSR();
    UINT8 ROL();
    UINT8 ROR();
    UINT8 BCC();
    UINT8 BCS();
    UINT8 BEQ();
    UINT8 BMI();
    UINT8 BNE();
    UINT8 BPL();
    UINT8 BVC();
    UINT8 BVS();
    UINT8 JMP();
    UINT8 JSR();
    UINT8 RTS();
    UINT8 RTI();
    UINT8 BRK();
    UINT8 CLC();
    UINT8 SEC();
    UINT8 CLI();
    UINT8 SEI();
    UINT8 CLD();
    UINT8 SED();
    UINT8 CLV();
    UINT8 NOP();
    UINT8 XXX();

    UINT16 m_AddressAbsolute = 0;
    UINT16 m_AddressRelative = 0;
    Instruction *m_pCurrentInstruction = nullptr;
    UINT8 m_Fetched = 0;
};