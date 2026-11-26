#include <SDL3/SDL.h>
#include <platform/native_input.h>

#include <stdio.h>

s32 g_padCommEnable = 1;

int main(void)
{
	// Keep the virtual device independent of any controllers attached to the test host.
	SDL_SetHint(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0x1209/0xc701");
	if (!Platform_InputInit())
	{
		return 1;
	}

	SDL_VirtualJoystickDesc desc;
	SDL_INIT_INTERFACE(&desc);
	desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
	desc.vendor_id = 0x1209;
	desc.product_id = 0xc701;
	desc.name = "CTR test controller";
	desc.nbuttons = 1;
	desc.naxes = 1;
	desc.button_mask = 1u << SDL_GAMEPAD_BUTTON_SOUTH;
	desc.axis_mask = 1u << SDL_GAMEPAD_AXIS_LEFTX;
	SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
	SDL_Joystick *joystick = id ? SDL_OpenJoystick(id) : NULL;
	int status = 1;
	if (joystick != NULL && SDL_SetJoystickVirtualButton(joystick, 0, true) &&
	    SDL_SetJoystickVirtualAxis(joystick, 0, 24000))
	{
		// Startup enumeration and the queued add event can both offer this ID.
		Platform_InputControllerAdded((int)id);
		Platform_InputControllerAdded((int)id);
		Platform_InputUpdate();
		struct PlatformInputPadSnapshot pads[PLATFORM_INPUT_PAD_COUNT];
		Platform_InputCapturePadSnapshots(pads, PLATFORM_INPUT_PAD_COUNT);
		unsigned slotsWithInput = 0;
		for (unsigned i = 0; i < PLATFORM_INPUT_PAD_COUNT; i++)
		{
			if (pads[i].connected && (pads[i].buttons[1] & 0x40) == 0 && pads[i].analog[2] > 0x80)
			{
				slotsWithInput++;
			}
		}
		printf("Controller input appeared in %u player slots\n", slotsWithInput);
		status = slotsWithInput == 1 ? 0 : 1;
		Platform_InputControllerRemoved((int)id);
	}
	else
	{
		fprintf(stderr, "Could not set up virtual gamepad: %s\n", SDL_GetError());
	}
	if (joystick != NULL)
	{
		SDL_CloseJoystick(joystick);
	}
	if (id != 0)
	{
		SDL_DetachVirtualJoystick(id);
	}
	Platform_InputShutdown();
	return status;
}
