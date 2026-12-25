#pragma once
#include <Windows.h>
#include <vector>

struct Envelope
{
    bool Start = false;
    bool Loop = false;
    bool Constant = false;
    UINT8 Volume = 0;
    UINT8 Divider = 0;
    UINT8 Decay = 0;
    void Clock();
    UINT8 Output()
    {
        return Constant ? Volume : Decay;
    }
};

struct Pulse
{
    Envelope Env{};
    bool Enabled = false;
    UINT8 Duty = 0;
    UINT8 Step = 0;
    UINT8 Length = 0;
    UINT16 Period = 0;
    UINT16 Timer = 0;
    bool SweepEnabled = false;
    bool SweepNegate = false;
    bool SweepReload = false;
    UINT8 SweepPeriod = 0;
    UINT8 SweepShift = 0;
    UINT8 SweepDivider = 0;
    int Target(bool OnesComplement);
    void ClockSweep(bool OnesComplement);
    UINT8 Output(bool OnesComplement);
};

struct Triangle
{
    bool Enabled = false;
    bool Control = false;
    bool Reload = false;
    UINT8 Length = 0;
    UINT8 Linear = 0;
    UINT8 LinearLoad = 0;
    UINT8 Step = 0;
    UINT16 Period = 0;
    UINT16 Timer = 0;
};

struct Noise
{
    Envelope Env{};
    bool Enabled = false;
    bool Mode = false;
    UINT8 Length = 0;
    UINT16 Period = 4;
    UINT16 Timer = 0;
    UINT16 Shift = 1;
};

class APU2A03
{
public:
	void CPUWrite(UINT16 Address, UINT8 Data);
    UINT8 ReadStatus();
    void Clock();

	int m_SampleRate = 44100; //44.1Hz
	std::vector<float> m_Samples;

private:
    void QuarterFrame();
    void HalfFrame();
    float Mix();
    Pulse m_Pulse[2];
    Triangle m_Triangle;
    Noise m_Noise;
    bool m_FiveStep = false;
    bool m_Odd = false;
    int m_FrameCycle = 0;
    double m_SampleClock = 0.0;
    float m_Sum = 0.0f;
    int m_SumCount = 0;
    float m_LastInput = 0.0f;
    float m_LastOutput = 0.0f;
};