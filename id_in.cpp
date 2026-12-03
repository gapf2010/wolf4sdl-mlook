//
//	ID Engine
//	ID_IN.c - Input Manager
//	v1.0d1
//	By Jason Blochowiak
//

//
//	This module handles dealing with the various input devices
//
//	Depends on: Memory Mgr (for demo recording), Sound Mgr (for timing stuff),
//				User Mgr (for command line parms)
//
//	Globals:
//		LastScan - The keyboard scan code of the last key pressed
//		LastASCII - The ASCII value of the last key pressed
//	DEBUG - there are more globals
//

#include "wl_def.h"


/*
=============================================================================

					GLOBAL VARIABLES

=============================================================================
*/


//
// configuration variables
//
boolean MousePresent;


// 	Global variables
volatile boolean    Keyboard[SDL_SCANCODE_COUNT];
volatile boolean	Paused;
volatile char		LastASCII;
volatile ScanCode	LastScan;

//KeyboardDef	KbdDefs = {0x1d,0x38,0x47,0x48,0x49,0x4b,0x4d,0x4f,0x50,0x51};
static KeyboardDef KbdDefs = {
    sc_Control,             // button0
    sc_Alt,                 // button1
    sc_Home,                // upleft
    sc_UpArrow,             // up
    sc_PgUp,                // upright
    sc_LeftArrow,           // left
    sc_RightArrow,          // right
    sc_End,                 // downleft
    sc_DownArrow,           // down
    sc_PgDn                 // downright
};

static SDL_Joystick *Joystick;
int JoyNumButtons;
static int JoyNumHats;

static bool GrabInput = false;

// Mouse movement accumulated since the last IN_CenterMouse() call
static float MouseOffsetX, MouseOffsetY;

/*
=============================================================================

					LOCAL VARIABLES

=============================================================================
*/
static	boolean		IN_Started;

static	Direction	DirTable[] =		// Quick lookup for total direction
{
    dir_NorthWest,	dir_North,	dir_NorthEast,
    dir_West,		dir_None,	dir_East,
    dir_SouthWest,	dir_South,	dir_SouthEast
};


///////////////////////////////////////////////////////////////////////////
//
//	INL_GetMouseButtons() - Gets the status of the mouse buttons from the
//		mouse driver
//
///////////////////////////////////////////////////////////////////////////
static int
INL_GetMouseButtons(void)
{
    int buttons = (int) SDL_GetMouseState(NULL, NULL);
    int middlePressed = buttons & SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE);
    int rightPressed = buttons & SDL_BUTTON_MASK(SDL_BUTTON_RIGHT);
    buttons &= ~(SDL_BUTTON_MASK(SDL_BUTTON_MIDDLE) | SDL_BUTTON_MASK(SDL_BUTTON_RIGHT));
    if(middlePressed) buttons |= 1 << 2;
    if(rightPressed) buttons |= 1 << 1;

    return buttons;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_GetJoyDelta() - Returns the relative movement of the specified
//		joystick (from +/-127)
//
///////////////////////////////////////////////////////////////////////////
void IN_GetJoyDelta(int *dx,int *dy)
{
    if(!Joystick)
    {
        *dx = *dy = 0;
        return;
    }

    SDL_UpdateJoysticks();
    int x = SDL_GetJoystickAxis(Joystick, 0) >> 8;
    int y = SDL_GetJoystickAxis(Joystick, 1) >> 8;

    if(param_joystickhat != -1)
    {
        uint8_t hatState = SDL_GetJoystickHat(Joystick, param_joystickhat);
        if(hatState & SDL_HAT_RIGHT)
            x += 127;
        else if(hatState & SDL_HAT_LEFT)
            x -= 127;
        if(hatState & SDL_HAT_DOWN)
            y += 127;
        else if(hatState & SDL_HAT_UP)
            y -= 127;

        if(x < -128) x = -128;
        else if(x > 127) x = 127;

        if(y < -128) y = -128;
        else if(y > 127) y = 127;
    }

    *dx = x;
    *dy = y;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_GetJoyFineDelta() - Returns the relative movement of the specified
//		joystick without dividing the results by 256 (from +/-127)
//
///////////////////////////////////////////////////////////////////////////
void IN_GetJoyFineDelta(int *dx, int *dy)
{
    if(!Joystick)
    {
        *dx = 0;
        *dy = 0;
        return;
    }

    SDL_UpdateJoysticks();
    int x = SDL_GetJoystickAxis(Joystick, 0);
    int y = SDL_GetJoystickAxis(Joystick, 1);

    if(x < -128) x = -128;
    else if(x > 127) x = 127;

    if(y < -128) y = -128;
    else if(y > 127) y = 127;

    *dx = x;
    *dy = y;
}

/*
===================
=
= IN_JoyButtons
=
===================
*/

int IN_JoyButtons()
{
    if(!Joystick) return 0;

    SDL_UpdateJoysticks();

    int res = 0;
    for(int i = 0; i < JoyNumButtons && i < 32; i++)
        res |= (SDL_GetJoystickButton(Joystick, i) ? 1 : 0) << i;
    return res;
}

boolean IN_JoyPresent()
{
    return Joystick != NULL;
}

static void IN_SetGrab(bool grab)
{
    GrabInput = grab;
    if(window)
        SDL_SetWindowRelativeMouseMode(window, grab);
    MouseOffsetX = MouseOffsetY = 0;
}

// Maps keys with the same meaning to the one the game checks for
static ScanCode IN_TranslateScan(SDL_Scancode scan, SDL_Keymod mod)
{
    switch(scan)
    {
        case SDL_SCANCODE_KP_ENTER: return SDL_SCANCODE_RETURN;
        case SDL_SCANCODE_RSHIFT:   return SDL_SCANCODE_LSHIFT;
        case SDL_SCANCODE_RALT:     return SDL_SCANCODE_LALT;
        case SDL_SCANCODE_RCTRL:    return SDL_SCANCODE_LCTRL;
        default: break;
    }

    if((mod & SDL_KMOD_NUM) == 0)
    {
        switch(scan)
        {
            case SDL_SCANCODE_KP_2: return SDL_SCANCODE_DOWN;
            case SDL_SCANCODE_KP_4: return SDL_SCANCODE_LEFT;
            case SDL_SCANCODE_KP_6: return SDL_SCANCODE_RIGHT;
            case SDL_SCANCODE_KP_8: return SDL_SCANCODE_UP;
            default: break;
        }
    }
    return scan;
}

static void processEvent(SDL_Event *event)
{
    switch (event->type)
    {
        // exit if the window is closed
        case SDL_EVENT_QUIT:
            Quit(NULL);
            break;

        // redraw the last frame when the window needs it (e.g. resized)
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            VL_PresentFrontBuffer();
            break;

        // check for keypresses
        case SDL_EVENT_KEY_DOWN:
        {
            SDL_Scancode scan = event->key.scancode;
            SDL_Keymod mod = event->key.mod;

            if(scan == SDL_SCANCODE_SCROLLLOCK || scan == SDL_SCANCODE_F12)
            {
                if(!event->key.repeat)
                    IN_SetGrab(!GrabInput);
                return;
            }

            if((scan == SDL_SCANCODE_RETURN || scan == SDL_SCANCODE_KP_ENTER) && (mod & SDL_KMOD_ALT))
            {
                if(!event->key.repeat)
                    VL_ToggleFullscreen();
                return;
            }

            LastScan = IN_TranslateScan(scan, mod);
            if(Keyboard[sc_Alt])
            {
                if(LastScan==SDL_SCANCODE_F4)
                    Quit(NULL);
            }

            // ASCII value of the key according to the keyboard layout,
            // including shift and caps lock (used for text input)
            SDL_Keycode key = SDL_GetKeyFromScancode(scan, mod, false);
            if(key == SDLK_KP_ENTER) key = SDLK_RETURN;
            if(key < 128 && (key >= ' ' || key == SDLK_BACKSPACE || key == SDLK_TAB
                    || key == SDLK_RETURN || key == SDLK_ESCAPE) && key != SDLK_DELETE)
                LastASCII = (char) key;

            if(LastScan < SDL_SCANCODE_COUNT)
                Keyboard[LastScan] = 1;
            if(LastScan == SDL_SCANCODE_PAUSE)
                Paused = true;
            break;
        }

        case SDL_EVENT_KEY_UP:
        {
            ScanCode key = IN_TranslateScan(event->key.scancode, event->key.mod);
            if(key < SDL_SCANCODE_COUNT)
                Keyboard[key] = 0;
            break;
        }

        case SDL_EVENT_MOUSE_MOTION:
            if(GrabInput)
            {
                MouseOffsetX += event->motion.xrel;
                MouseOffsetY += event->motion.yrel;
            }
            break;
    }
}

void IN_WaitAndProcessEvents()
{
    SDL_Event event;
    if(!SDL_WaitEvent(&event)) return;
    do
    {
        processEvent(&event);
    }
    while(SDL_PollEvent(&event));
}

void IN_ProcessEvents()
{
    SDL_Event event;

    while (SDL_PollEvent(&event))
    {
        processEvent(&event);
    }
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_Startup() - Starts up the Input Mgr
//
///////////////////////////////////////////////////////////////////////////
void
IN_Startup(void)
{
	if (IN_Started)
		return;

    IN_ClearKeysDown();

    int numJoysticks = 0;
    SDL_JoystickID *joysticks = SDL_GetJoysticks(&numJoysticks);
    if(joysticks && param_joystickindex >= 0 && param_joystickindex < numJoysticks)
    {
        Joystick = SDL_OpenJoystick(joysticks[param_joystickindex]);
        if(Joystick)
        {
            JoyNumButtons = SDL_GetNumJoystickButtons(Joystick);
            if(JoyNumButtons > 32) JoyNumButtons = 32;      // only up to 32 buttons are supported
            JoyNumHats = SDL_GetNumJoystickHats(Joystick);
            if(param_joystickhat < -1 || param_joystickhat >= JoyNumHats)
                Quit("The joystickhat param must be between 0 and %i!", JoyNumHats - 1);
        }
    }
    SDL_free(joysticks);

    // In fullscreen the mouse is captured right away. In a window,
    // press F12 or Scroll Lock to capture/release it.
    IN_SetGrab(fullscreen != 0);

    // I didn't find a way to ask libSDL whether a mouse is present, yet...
    MousePresent = true;

    IN_Started = true;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_Shutdown() - Shuts down the Input Mgr
//
///////////////////////////////////////////////////////////////////////////
void
IN_Shutdown(void)
{
	if (!IN_Started)
		return;

    if(Joystick)
        SDL_CloseJoystick(Joystick);

	IN_Started = false;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_ClearKeysDown() - Clears the keyboard array
//
///////////////////////////////////////////////////////////////////////////
void
IN_ClearKeysDown(void)
{
	LastScan = sc_None;
	LastASCII = key_None;
	memset ((void *) Keyboard,0,sizeof(Keyboard));
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_ReadControl() - Reads the device associated with the specified
//		player and fills in the control info struct
//
///////////////////////////////////////////////////////////////////////////
void
IN_ReadControl(int player,ControlInfo *info)
{
	word		buttons;
	int			dx,dy;
	Motion		mx,my;

	dx = dy = 0;
	mx = my = motion_None;
	buttons = 0;

	IN_ProcessEvents();

    if (Keyboard[KbdDefs.upleft])
        mx = motion_Left,my = motion_Up;
    else if (Keyboard[KbdDefs.upright])
        mx = motion_Right,my = motion_Up;
    else if (Keyboard[KbdDefs.downleft])
        mx = motion_Left,my = motion_Down;
    else if (Keyboard[KbdDefs.downright])
        mx = motion_Right,my = motion_Down;

    if (Keyboard[KbdDefs.up])
        my = motion_Up;
    else if (Keyboard[KbdDefs.down])
        my = motion_Down;

    if (Keyboard[KbdDefs.left])
        mx = motion_Left;
    else if (Keyboard[KbdDefs.right])
        mx = motion_Right;

    if (Keyboard[KbdDefs.button0])
        buttons += 1 << 0;
    if (Keyboard[KbdDefs.button1])
        buttons += 1 << 1;

	dx = mx * 127;
	dy = my * 127;

	info->x = dx;
	info->xaxis = mx;
	info->y = dy;
	info->yaxis = my;
	info->button0 = (buttons & (1 << 0)) != 0;
	info->button1 = (buttons & (1 << 1)) != 0;
	info->button2 = (buttons & (1 << 2)) != 0;
	info->button3 = (buttons & (1 << 3)) != 0;
	info->dir = DirTable[((my + 1) * 3) + (mx + 1)];
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_WaitForKey() - Waits for a scan code, then clears LastScan and
//		returns the scan code
//
///////////////////////////////////////////////////////////////////////////
ScanCode
IN_WaitForKey(void)
{
	ScanCode	result;

	while ((result = LastScan)==0)
		IN_WaitAndProcessEvents();
	LastScan = 0;
	return(result);
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_WaitForASCII() - Waits for an ASCII char, then clears LastASCII and
//		returns the ASCII value
//
///////////////////////////////////////////////////////////////////////////
char
IN_WaitForASCII(void)
{
	char		result;

	while ((result = LastASCII)==0)
		IN_WaitAndProcessEvents();
	LastASCII = '\0';
	return(result);
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_Ack() - waits for a button or key press.  If a button is down, upon
// calling, it must be released for it to be recognized
//
///////////////////////////////////////////////////////////////////////////

boolean	btnstate[NUMBUTTONS];

void IN_StartAck(void)
{
    IN_ProcessEvents();
//
// get initial state of everything
//
	IN_ClearKeysDown();
	memset(btnstate, 0, sizeof(btnstate));

	int buttons = IN_JoyButtons() << 4;

	if(MousePresent)
		buttons |= IN_MouseButtons();

	for(int i = 0; i < NUMBUTTONS; i++, buttons >>= 1)
		if(buttons & 1)
			btnstate[i] = true;
}


boolean IN_CheckAck (void)
{
    IN_ProcessEvents();
//
// see if something has been pressed
//
	if(LastScan)
		return true;

	int buttons = IN_JoyButtons() << 4;

	if(MousePresent)
		buttons |= IN_MouseButtons();

	for(int i = 0; i < NUMBUTTONS; i++, buttons >>= 1)
	{
		if(buttons & 1)
		{
			if(!btnstate[i])
            {
                // Wait until button has been released
                do
                {
                    IN_WaitAndProcessEvents();
                    buttons = IN_JoyButtons() << 4;

                    if(MousePresent)
                        buttons |= IN_MouseButtons();
                }
                while(buttons & (1 << i));

				return true;
            }
		}
		else
			btnstate[i] = false;
	}

	return false;
}


void IN_Ack (void)
{
	IN_StartAck ();

    do
    {
        IN_WaitAndProcessEvents();
    }
	while(!IN_CheckAck ());
}


///////////////////////////////////////////////////////////////////////////
//
//	IN_UserInput() - Waits for the specified delay time (in ticks) or the
//		user pressing a key or a mouse button. If the clear flag is set, it
//		then either clears the key or waits for the user to let the mouse
//		button up.
//
///////////////////////////////////////////////////////////////////////////
boolean IN_UserInput(longword delay)
{
	longword	lasttime;

	lasttime = GetTimeCount();
	IN_StartAck ();
	do
	{
        IN_ProcessEvents();
		if (IN_CheckAck())
			return true;
        SDL_Delay(5);
	} while (GetTimeCount() - lasttime < delay);
	return(false);
}

//===========================================================================

/*
===================
=
= IN_MouseButtons
=
===================
*/
int IN_MouseButtons (void)
{
	if (MousePresent)
		return INL_GetMouseButtons();
	else
		return 0;
}

bool IN_IsInputGrabbed()
{
    return GrabInput;
}

///////////////////////////////////////////////////////////////////////////
//
//	IN_GetMouseOffset() - Returns how far the mouse moved since the last
//		call to IN_CenterMouse() (works like the distance of the mouse
//		cursor from the center of the screen in the original code)
//
///////////////////////////////////////////////////////////////////////////
void IN_GetMouseOffset(int *dx, int *dy)
{
    IN_ProcessEvents();
    *dx = (int) MouseOffsetX;
    *dy = (int) MouseOffsetY;
}

void IN_CenterMouse()
{
    // Keep the fractions, so slow movements are not lost
    MouseOffsetX -= (int) MouseOffsetX;
    MouseOffsetY -= (int) MouseOffsetY;
}
