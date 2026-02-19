#include "Input.h"

bool Input::IsVkDown(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

// Default mapping (WASD)
static const Input::KeyAssign defaultKeys[] =
{
    { Input::PAD_UP,    'W' },
    { Input::PAD_LEFT,  'A' },
    { Input::PAD_DOWN,  'S' },
    { Input::PAD_RIGHT, 'D' },

    { Input::PAD_TRG1,  VK_SPACE },
    { 0u, 0 }
};

void Input::Init()
{
    SetKeyAssign(defaultKeys);
}

void Input::SetKeyAssign(const KeyAssign* data)
{
    keyAssign = data;
}

void Input::Update()
{
    uint32_t old_state = state;
    state = 0;

    // Check mapping
    if (keyAssign)
    {
        const KeyAssign* assign = keyAssign;

        while (assign->bit)
        {
            if (IsVkDown(assign->vk))
                state |= assign->bit;

            ++assign;
        }
    }

    // Trigger logic
    trigger = (~old_state) & state;
    triggerUp = old_state & (~state);

    ComputeRepeat();
}

void Input::ComputeRepeat()
{
    repeat = state;

    for (int i = 7; i > 0; --i)
    {
        old[i] = old[i - 1];
        repeat &= old[i];
    }

    old[0] = state & (~repeat);
    repeat |= trigger;
}

bool Input::Down(uint32_t bit) const
{
    return (state & bit) != 0;
}

bool Input::Pressed(uint32_t bit) const
{
    return (trigger & bit) != 0;
}

bool Input::Released(uint32_t bit) const
{
    return (triggerUp & bit) != 0;
}

bool Input::Repeated(uint32_t bit) const
{
    return (repeat & bit) != 0;
}
