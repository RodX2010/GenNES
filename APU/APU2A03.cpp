#include "APU2A03.h"

static const UINT8 LengthTable[32] =
{
    10, 254, 20, 2, 40, 4, 80, 6, 160, 8, 60, 10, 14, 12, 26, 14,
    12, 16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30
};

static const UINT16 NoiseTable[16] =
{
    4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068
};

static const UINT8 DutyTable[4][8] =
{
    { 0,1,0,0,0,0,0,0 }, { 0,1,1,0,0,0,0,0 },
    { 0,1,1,1,1,0,0,0 }, { 1,0,0,1,1,1,1,1 }
};

void APU2A03::CPUWrite(UINT16 Address, UINT8 Data)
{
    if (Address >= 0x4000 && Address <= 0x4007)
    {
        Pulse& Pulse = m_Pulse[(Address >> 2) & 1];
        switch (Address & 3)
        {
        case 0:
            Pulse.Duty = Data >> 6;
            Pulse.Env.Loop = (Data & 0x20) != 0;
            Pulse.Env.Constant = (Data & 0x10) != 0;
            Pulse.Env.Volume = Data & 0x0F;
            break;

        case 1:
            Pulse.SweepEnabled = (Data & 0x80) != 0;
            Pulse.SweepPeriod = (Data >> 4) & 7;
            Pulse.SweepNegate = (Data & 0x08) != 0;
            Pulse.SweepShift = Data & 7;
            Pulse.SweepReload = true;
            break;

        case 2:
            Pulse.Period = (Pulse.Period & 0x700) | Data;
            break;

        case 3:
            Pulse.Period = (Pulse.Period & 0xFF) | ((Data & 7) << 8);
            if (Pulse.Enabled) Pulse.Length = LengthTable[Data >> 3];
            Pulse.Step = 0;
            Pulse.Env.Start = true;
            break;
        }

        return;
    }

    switch (Address)
    {
    case 0x4008:
        m_Triangle.Control = (Data & 0x80) != 0;
        m_Triangle.LinearLoad = Data & 0x7F;
        break;

    case 0x400A:
        m_Triangle.Period = (m_Triangle.Period & 0x700) | Data;
        break;

    case 0x400B:
        m_Triangle.Period = (m_Triangle.Period & 0xFF) | ((Data & 7) << 8);
        if (m_Triangle.Enabled) m_Triangle.Length = LengthTable[Data >> 3];
        m_Triangle.Reload = true;
        break;

    case 0x400C:
        m_Noise.Env.Loop = (Data & 0x20) != 0;
        m_Noise.Env.Constant = (Data & 0x10) != 0;
        m_Noise.Env.Volume = Data & 0x0F;
        break;

    case 0x400E:
        m_Noise.Mode = (Data & 0x80) != 0;
        m_Noise.Period = NoiseTable[Data & 0x0F];
        break;

    case 0x400F:
        if (m_Noise.Enabled) m_Noise.Length = LengthTable[Data >> 3];
        m_Noise.Env.Start = true;
        break;

    case 0x4015:
        m_Pulse[0].Enabled = (Data & 1) != 0;
        m_Pulse[1].Enabled = (Data & 2) != 0;
        m_Triangle.Enabled = (Data & 4) != 0;
        m_Noise.Enabled = (Data & 8) != 0;
        if (!m_Pulse[0].Enabled) m_Pulse[0].Length = 0;
        if (!m_Pulse[1].Enabled) m_Pulse[1].Length = 0;
        if (!m_Triangle.Enabled) m_Triangle.Length = 0;
        if (!m_Noise.Enabled) m_Noise.Length = 0;
        break;

    case 0x4017:
        m_FiveStep = (Data & 0x80) != 0;
        m_FrameCycle = 0;
        if (m_FiveStep)
        {
            QuarterFrame();
            HalfFrame();
        }
        break;

    }
}

void Envelope::Clock()
{
    if (Start)
    {
        Start = false;
        Decay = 15;
        Divider = Volume;
    }
    else if (Divider == 0)
    {
        Divider = Volume;
        if (Decay > 0) --Decay;
        else if (Loop) Decay = 15;
    }
    else
        --Divider;
}

int Pulse::Target(bool OnesComplement)
{
    int Change = Period >> SweepShift;
    if (SweepNegate)
        Change = OnesComplement ? -Change - 1 : -Change;

    return Period + Change;
}

void Pulse::ClockSweep(bool OnesComplement)
{
    int New = Target(OnesComplement);
    if (SweepDivider == 0 && SweepEnabled && SweepShift > 0 && Period >= 8 && New <= 0x7FF)
        Period = static_cast<UINT16>(New < 0 ? 0 : New);

    if (SweepDivider == 0 || SweepReload)
    {
        SweepDivider = SweepPeriod;
        SweepReload = false;
    }
    else
        --SweepDivider;
}

UINT8 Pulse::Output(bool OnesComplement)
{
    if (Length == 0 || Period < 8 || Target(OnesComplement) > 0x7FF || !DutyTable[Duty][Step])
        return 0;

    return Env.Output();
}

UINT8 APU2A03::ReadStatus()
{
    return (m_Pulse[0].Length ? 1 : 0) | (m_Pulse[1].Length ? 2 : 0) | (m_Triangle.Length ? 4 : 0) | (m_Noise.Length ? 8 : 0);
}

void APU2A03::QuarterFrame()
{
    m_Pulse[0].Env.Clock();
    m_Pulse[1].Env.Clock();
    m_Noise.Env.Clock();

    if (m_Triangle.Reload)
        m_Triangle.Linear = m_Triangle.LinearLoad;
    else if (m_Triangle.Linear > 0)
        --m_Triangle.Linear;

    if (!m_Triangle.Control)
        m_Triangle.Reload = false;
}

void APU2A03::HalfFrame()
{
    for (int i = 0; i < 2; ++i)
    {
        Pulse& P = m_Pulse[i];
        if (P.Length > 0 && !P.Env.Loop) --P.Length;
        P.ClockSweep(i == 0);
    }

    if (m_Triangle.Length > 0 && !m_Triangle.Control)
        --m_Triangle.Length;

    if (m_Noise.Length > 0 && !m_Noise.Env.Loop)
        --m_Noise.Length;
}

float APU2A03::Mix()
{
    static const UINT8 Wave[32] =
    {
        15,14,13,12,11,10,9,8,7,6,5,4,3,2,1,0,
        0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    };

    float P = static_cast<float>(m_Pulse[0].Output(true) + m_Pulse[1].Output(false));
    float T = Wave[m_Triangle.Step];
    float N = (m_Noise.Length && !(m_Noise.Shift & 1)) ? m_Noise.Env.Output() : 0.0f;

    float PulseOut = P > 0 ? 95.88f / (8128.0f / P + 100.0f) : 0.0f;
    float TND = T / 8227.0f + N / 12241.0f;
    float TNDOut = TND > 0 ? 159.79f / (1.0f / TND + 100.0f) : 0.0f;
    return PulseOut + TNDOut;
}

void APU2A03::Clock()
{
    m_Odd = !m_Odd;
    if (m_Odd)
    {
        for (Pulse& P : m_Pulse)
        {
            if (P.Timer == 0) { P.Timer = P.Period; P.Step = (P.Step + 1) & 7; }
            else --P.Timer;
        }
    }

    if (m_Triangle.Timer == 0)
    {
        m_Triangle.Timer = m_Triangle.Period;
        if (m_Triangle.Length && m_Triangle.Linear && m_Triangle.Period >= 2)
            m_Triangle.Step = (m_Triangle.Step + 1) & 31;
    }
    else
        --m_Triangle.Timer;

    if (m_Noise.Timer == 0)
    {
        m_Noise.Timer = m_Noise.Period - 1;
        UINT16 Feedback = (m_Noise.Shift ^ (m_Noise.Shift >> (m_Noise.Mode ? 6 : 1))) & 1;
        m_Noise.Shift = (m_Noise.Shift >> 1) | (Feedback << 14);
    }
    else
        --m_Noise.Timer;

    ++m_FrameCycle;
    int Last = m_FiveStep ? 37281 : 29829;
    if (m_FrameCycle == 7457 || m_FrameCycle == 22371)
        QuarterFrame();

    else if (m_FrameCycle == 14913 || m_FrameCycle == Last)
    {
        QuarterFrame();
        HalfFrame();
    }
    if (m_FrameCycle > Last)
        m_FrameCycle = 0;

    m_Sum += Mix();
    ++m_SumCount;
    m_SampleClock += m_SampleRate;
    if (m_SampleClock >= 1789773.0)
    {
        m_SampleClock -= 1789773.0;
        float Input = m_Sum / m_SumCount;
        m_LastOutput = Input - m_LastInput + 0.996f * m_LastOutput;
        m_LastInput = Input;
        m_Samples.push_back(m_LastOutput);
        m_Sum = 0.0f;
        m_SumCount = 0;
    }
}
