#pragma once
#include <Windows.h>
#include <cstdint>

class Input
{
public:

    // PAD bits (like your sample)
    enum PadBit : uint32_t
    {
        PAD_UP = 1u << 0,
        PAD_DOWN = 1u << 1,
        PAD_LEFT = 1u << 2,
        PAD_RIGHT = 1u << 3,

        PAD_START = 1u << 4,
        PAD_SELECT = 1u << 5,

        PAD_TRG1 = 1u << 6,
        PAD_TRG2 = 1u << 7,
        PAD_TRG3 = 1u << 8,
        PAD_TRG4 = 1u << 9,
    };

    struct KeyAssign
    {
        uint32_t bit;
        int      vk;
    };

    void Init();
    void Update();

    void SetKeyAssign(const KeyAssign* data);

    bool Down(uint32_t bit) const;
    bool Pressed(uint32_t bit) const;
    bool Released(uint32_t bit) const;
    bool Repeated(uint32_t bit) const;

private:

    uint32_t state = 0;
    uint32_t trigger = 0;
    uint32_t triggerUp = 0;
    uint32_t repeat = 0;

    uint32_t old[8]{};

    const KeyAssign* keyAssign = nullptr;

    static bool IsVkDown(int vk);
    void ComputeRepeat();
};
