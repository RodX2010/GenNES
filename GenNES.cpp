#include <Windows.h>
#include <SDL.h>
#include <iostream>
#include <vector>
#include "./CPU/CPU6502.h"
#include "./Bus/Bus.h"
#include "./Cartridge/Cartridge.h"
#include "./PPU/PPU2C02.h"

UINT g_WindowWidth = 256;
UINT g_WindowHeight = 240;
UINT g_WindowScale = 3;

std::wstring PickROM()
{
    wchar_t Path[MAX_PATH] = L"";

    OPENFILENAMEW Dialog{};
    Dialog.lStructSize = sizeof(Dialog);
    Dialog.lpstrFilter = L"NES ROMs (*.nes)\0*.nes\0All files (*.*)\0*.*\0";
    Dialog.lpstrFile = Path;
    Dialog.nMaxFile = MAX_PATH;
    Dialog.lpstrTitle = L"Select a ROM";
    Dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (!GetOpenFileNameW(&Dialog))
        return L"";

    return Path;
}

int main(int argc, char *argv[])
{
    int Result = SDL_Init(SDL_INIT_EVERYTHING);
    if (Result)
    {
        std::cerr << "SDL_Init failed with: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_Window *pWindow = SDL_CreateWindow("GenNES", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, g_WindowWidth * g_WindowScale, g_WindowHeight * g_WindowScale, SDL_WINDOW_SHOWN);
    if (!pWindow)
    {
        std::cerr << "SDL_CreateWindow failed with: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    SDL_Renderer *pRenderer = SDL_CreateRenderer(pWindow, -1, SDL_RENDERER_ACCELERATED);
    if (!pRenderer)
    {
        std::cerr << "SDL_CreateRenderer failed with: " << SDL_GetError() << std::endl;
        return -1;
    }

    SDL_RenderSetLogicalSize(pRenderer, g_WindowWidth, g_WindowHeight);
    SDL_Texture *pBackBuffer = SDL_CreateTexture(pRenderer, SDL_PIXELFORMAT_RGBA32, 0, g_WindowWidth, g_WindowHeight);
    if (!pBackBuffer)
    {
        std::cerr << "SDL_CreateTexture failed with: " << SDL_GetError() << std::endl;
        return -1;
    }

    std::vector<UINT> FrameBuffer(g_WindowWidth * g_WindowHeight,0xFF000000);
    SDL_UpdateTexture(pBackBuffer, nullptr, FrameBuffer.data(), g_WindowWidth * sizeof(UINT));

    Bus Bus;
    CPU6502 CPU;
    Cartridge Cartridge;
    PPU2C02 PPU;

    CPU.ConnectBus(&Bus);

    std::wstring FilePath = PickROM();
    if (FilePath.empty())
        return 0;
    
    if (!Cartridge.Load(FilePath))
    {
        MessageBoxW(nullptr, L"Couldn't load that ROM. It may use an unsupported mapper.",
                    L"GenNES", MB_OK | MB_ICONERROR);
        return -1;
    }

    Bus.ConnectCartridge(&Cartridge);
    PPU.ConnectCartridge(&Cartridge);
    Bus.ConnectPPU(&PPU);

    CPU.Reset();
    PPU.Reset();

    APU2A03 APU;
    Bus.ConnectAPU(&APU);

    SDL_AudioSpec Want{};
    Want.freq = APU.m_SampleRate;
    Want.format = AUDIO_F32SYS;
    Want.channels = 1;
    Want.samples = 512;
    SDL_AudioDeviceID Audio = SDL_OpenAudioDevice(nullptr, 0, &Want, nullptr, 0);
    if (!Audio)
        std::cerr << "SDL_OpenAudioDevice failed with: " << SDL_GetError() << std::endl;
    else
        SDL_PauseAudioDevice(Audio, 0);

    SDL_GameController* Pads[2]{};
    bool Running = true;
    while (Running)
    {
        SDL_Event Event{};
        while (SDL_PollEvent(&Event))
        {
            switch (Event.type)
            {
            case SDL_QUIT:
                Running = false;
                break;

            case SDL_CONTROLLERDEVICEADDED:
                for (auto& Pad : Pads)
                {
                    if (!Pad)
                    {
                        Pad = SDL_GameControllerOpen(Event.cdevice.which);
                        break;
                    }
                    if (SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(Event.cdevice.which)) == Pad)
                        break;
                }
                break;

            case SDL_CONTROLLERDEVICEREMOVED:
                for (auto& Pad : Pads)
                {
                    if (Pad && Pad == SDL_GameControllerFromInstanceID(Event.cdevice.which))
                    {
                        SDL_GameControllerClose(Pad);
                        Pad = nullptr;
                    }
                }
                break;

            }
        }

        const UINT8* Keys = SDL_GetKeyboardState(nullptr);
        const SDL_Scancode Map[8] = //Player 1 Map
        {
            SDL_SCANCODE_X, SDL_SCANCODE_Z,            // A, B
            SDL_SCANCODE_RSHIFT, SDL_SCANCODE_RETURN,  // Select, Start
            SDL_SCANCODE_UP, SDL_SCANCODE_DOWN,        // Up, Down
            SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT      // Left, Right
        };


        Bus.m_Buttons = 0;
        for (int i = 0; i < 8; ++i)
            if (Keys[Map[i]])
                Bus.m_Buttons |= 1 << i;

        const SDL_Scancode Map2[8] = //Player 2 Map
        {
            SDL_SCANCODE_K, SDL_SCANCODE_J,  // A, B
            SDL_SCANCODE_U, SDL_SCANCODE_I,  // Select, Start
            SDL_SCANCODE_W, SDL_SCANCODE_S,  // Up, Down
            SDL_SCANCODE_A, SDL_SCANCODE_D   // Left, Right
        };


        Bus.m_Buttons2 = 0;
        for (int i = 0; i < 8; ++i)
            if (Keys[Map2[i]])
                Bus.m_Buttons2 |= 1 << i;

        auto ReadPad = [](SDL_GameController* Pad) -> UINT8
        {
            if (!Pad)
                return 0;

            auto Down = [Pad](SDL_GameControllerButton Button)
            {
                return SDL_GameControllerGetButton(Pad, Button) != 0;
            };

            const int DeadZone = 16000;
            int X = SDL_GameControllerGetAxis(Pad, SDL_CONTROLLER_AXIS_LEFTX);
            int Y = SDL_GameControllerGetAxis(Pad, SDL_CONTROLLER_AXIS_LEFTY);

            UINT8 Result = 0;
            if (Down(SDL_CONTROLLER_BUTTON_A))     Result |= 0x01;   // NES A
            if (Down(SDL_CONTROLLER_BUTTON_X))     Result |= 0x02;   // NES B
            if (Down(SDL_CONTROLLER_BUTTON_BACK))  Result |= 0x04;   // Select
            if (Down(SDL_CONTROLLER_BUTTON_START)) Result |= 0x08;   // Start
            if (Down(SDL_CONTROLLER_BUTTON_DPAD_UP)    || Y < -DeadZone) Result |= 0x10; // D-Pad Up
            if (Down(SDL_CONTROLLER_BUTTON_DPAD_DOWN)  || Y >  DeadZone) Result |= 0x20; // D-Pad Down
            if (Down(SDL_CONTROLLER_BUTTON_DPAD_LEFT)  || X < -DeadZone) Result |= 0x40; // D-Pad Left
            if (Down(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || X >  DeadZone) Result |= 0x80; // D-Pad Right
            return Result;
        };

        Bus.m_Buttons  |= ReadPad(Pads[0]);
        Bus.m_Buttons2 |= ReadPad(Pads[1]);

        CPU.Clock();
        Bus.PPUClock();

        while (!PPU.FrameComplete())
        {
            CPU.Clock();
            APU.Clock();

            for (int i = 0; i < 3; ++i)
                Bus.PPUClock();

            if (PPU.NMIRequested() == true && CPU.Complete() == true)
            {
                PPU.SetNMIRequested(false);
                CPU.NMI();
            }
        }

        if (Audio)
        {
            SDL_QueueAudio(Audio, APU.m_Samples.data(), static_cast<Uint32>(APU.m_Samples.size() * sizeof(float)));

            while (SDL_GetQueuedAudioSize(Audio) > APU.m_SampleRate / 20 * sizeof(float))
                SDL_Delay(1);
        }

        APU.m_Samples.clear();
        SDL_UpdateTexture(pBackBuffer, nullptr, PPU.GetScreen().data(), 256 * sizeof(UINT));
        SDL_RenderClear(pRenderer);
        SDL_RenderCopy(pRenderer, pBackBuffer, nullptr, nullptr);
        SDL_RenderPresent(pRenderer);
    }

    return 0;
}