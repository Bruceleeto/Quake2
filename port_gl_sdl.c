#include <stdio.h>

#include <kos.h>
#include <kos/thread.h>
#include <dc/pvr.h>
#include <arch/timer.h>
#include <malloc.h>


#include "ref_gl/gl_local.h"
#include "client/keys.h"
#include "quake2.h"

static int _width = 640;
static int _height = 480;
static int frame_count = 0;
static int frame_time_total = 0;
static int last_report = 0;
static maple_device_t *kbd_dev = NULL;
static kbd_state_t *kbd_state = NULL;
static uint8_t old_kbd_modifiers = 0;

KOS_INIT_FLAGS(INIT_DEFAULT);
int _old_button_state = 0;
static int _old_start = 0;




/*****************************************************************************/

void InitKeyboard(void) {
    kbd_dev = maple_enum_type(0, MAPLE_FUNC_KEYBOARD);
    if (kbd_dev) {
        printf("Keyboard found at %c%d\n", 'A' + (kbd_dev->port), kbd_dev->unit);
        kbd_state = maple_dev_status(kbd_dev);
    } else {
        printf("No keyboard detected\n");
    }
}

static int kos_to_quake2_key(int key) {
    if (key >= KBD_KEY_A && key <= KBD_KEY_Z)
        return 'a' + (key - KBD_KEY_A);

    if (key >= KBD_KEY_1 && key <= KBD_KEY_9)
        return '1' + (key - KBD_KEY_1);

    if (key == KBD_KEY_0) return '0';

    switch (key) {
        case KBD_KEY_ENTER:     return K_ENTER;
        case KBD_KEY_ESCAPE:    return K_ESCAPE;
        case KBD_KEY_BACKSPACE: return K_BACKSPACE;
        case KBD_KEY_TAB:       return K_TAB;
        case KBD_KEY_SPACE:     return K_SPACE;
        case KBD_KEY_MINUS:     return '-';
        case KBD_KEY_PLUS:      return '=';
        case KBD_KEY_LBRACKET:  return '[';
        case KBD_KEY_RBRACKET:  return ']';
        case KBD_KEY_BACKSLASH: return '\\';
        case KBD_KEY_SEMICOLON: return ';';
        case KBD_KEY_QUOTE:     return '\'';
        case KBD_KEY_TILDE:     return '`';
        case KBD_KEY_COMMA:     return ',';
        case KBD_KEY_PERIOD:    return '.';
        case KBD_KEY_SLASH:     return '/';
        case KBD_KEY_F1:        return K_F1;
        case KBD_KEY_F2:        return K_F2;
        case KBD_KEY_F3:        return K_F3;
        case KBD_KEY_F4:        return K_F4;
        case KBD_KEY_F5:        return K_F5;
        case KBD_KEY_F6:        return K_F6;
        case KBD_KEY_F7:        return K_F7;
        case KBD_KEY_F8:        return K_F8;
        case KBD_KEY_F9:        return K_F9;
        case KBD_KEY_F10:       return K_F10;
        case KBD_KEY_F11:       return K_F11;
        case KBD_KEY_F12:       return K_F12;
        case KBD_KEY_INSERT:    return K_INS;
        case KBD_KEY_DEL:       return K_DEL;
        case KBD_KEY_HOME:      return K_HOME;
        case KBD_KEY_END:       return K_END;
        case KBD_KEY_PGUP:      return K_PGUP;
        case KBD_KEY_PGDOWN:    return K_PGDN;
        case KBD_KEY_UP:        return K_UPARROW;
        case KBD_KEY_DOWN:      return K_DOWNARROW;
        case KBD_KEY_LEFT:      return K_LEFTARROW;
        case KBD_KEY_RIGHT:     return K_RIGHTARROW;
        case KBD_KEY_PAD_DIVIDE:   return K_KP_SLASH;
        case KBD_KEY_PAD_MULTIPLY: return '*';
        case KBD_KEY_PAD_MINUS:    return K_KP_MINUS;
        case KBD_KEY_PAD_PLUS:     return K_KP_PLUS;
        case KBD_KEY_PAD_ENTER:    return K_KP_ENTER;
        case KBD_KEY_PAD_1:        return K_KP_END;
        case KBD_KEY_PAD_2:        return K_KP_DOWNARROW;
        case KBD_KEY_PAD_3:        return K_KP_PGDN;
        case KBD_KEY_PAD_4:        return K_KP_LEFTARROW;
        case KBD_KEY_PAD_5:        return K_KP_5;
        case KBD_KEY_PAD_6:        return K_KP_RIGHTARROW;
        case KBD_KEY_PAD_7:        return K_KP_HOME;
        case KBD_KEY_PAD_8:        return K_KP_UPARROW;
        case KBD_KEY_PAD_9:        return K_KP_PGUP;
        case KBD_KEY_PAD_0:        return K_KP_INS;
        case KBD_KEY_PAD_PERIOD:   return K_KP_DEL;
        case KBD_KEY_PAUSE:        return K_PAUSE;
        default: return 0;
    }
}

void HandleKeyboard(void) {
    maple_device_t *dev = maple_enum_type(0, MAPLE_FUNC_KEYBOARD);
    if (!dev) return;

    kbd_state_t *state = kbd_get_state(dev);
    if (!state) return;

    // Modifier keys (shift, ctrl, alt)
    uint8_t mods = state->cond.modifiers.raw;

    if ((mods & KBD_MOD_SHIFT) != (old_kbd_modifiers & KBD_MOD_SHIFT))
        Quake2_SendKey(K_SHIFT, (mods & KBD_MOD_SHIFT) ? true : false);

    if ((mods & KBD_MOD_CTRL) != (old_kbd_modifiers & KBD_MOD_CTRL))
        Quake2_SendKey(K_CTRL, (mods & KBD_MOD_CTRL) ? true : false);

    if ((mods & KBD_MOD_ALT) != (old_kbd_modifiers & KBD_MOD_ALT))
        Quake2_SendKey(K_ALT, (mods & KBD_MOD_ALT) ? true : false);

    old_kbd_modifiers = mods;

    // Regular keys — only send on transitions
    for (int i = KBD_KEY_A; i <= KBD_KEY_S3; i++) {
        int q2key = kos_to_quake2_key(i);
        if (!q2key) continue;

        if (state->key_states[i].value == KEY_STATE_CHANGED_DOWN)
            Quake2_SendKey(q2key, true);
        else if (state->key_states[i].value == KEY_STATE_CHANGED_UP)
            Quake2_SendKey(q2key, false);
    }
}

qboolean GLimp_InitGL(void);

static void setupWindow(qboolean fullscreen) { }


int GLimp_SetMode(int *pwidth, int *pheight, int mode, qboolean fullscreen) {
    int width = 0, height = 0;

    ri.Con_Printf(PRINT_ALL, "Initializing OpenGL display\n");
    ri.Con_Printf(PRINT_ALL, "...setting mode %d:", mode);

    if (!ri.Vid_GetModeInfo(&width, &height, mode)) {
        ri.Con_Printf(PRINT_ALL, " invalid mode\n");
        return rserr_invalid_mode;
    }

    ri.Con_Printf(PRINT_ALL, " %d %d\n", width, height);

    _width = width;
    _height = height;
    *pwidth = width;
    *pheight = height;

    setupWindow(fullscreen);
    ri.Vid_NewWindow(width, height);

    return rserr_ok;
}

void GLimp_Shutdown(void) {

}

int GLimp_Init(void *hinstance, void *wndproc) {
    setupWindow(false);

    return true;
}

void GLimp_BeginFrame(float camera_seperation) { }

void GLimp_EndFrame(void) {
    Draw_FlushBatch();
    pvr_scene_finish();

}

void GLimp_AppActivate(qboolean active) { }

void HandleInput(void) {
    MAPLE_FOREACH_BEGIN(MAPLE_FUNC_CONTROLLER, cont_state_t, state)
        int button_state = 0;

        // Quit combo: Start + A + B + X + Y (instant)
        if ((state->buttons & CONT_START) &&
            (state->buttons & CONT_A) &&
            (state->buttons & CONT_B) &&
            (state->buttons & CONT_X) &&
            (state->buttons & CONT_Y))
        {
            ri.Cmd_ExecuteText(EXEC_NOW, "quit");
            break;
        }

        // D-Pad: movement
        Quake2_SendKey(K_UPARROW,    (state->buttons & CONT_DPAD_UP)    ? true : false);
        Quake2_SendKey(K_DOWNARROW,  (state->buttons & CONT_DPAD_DOWN)  ? true : false);
        Quake2_SendKey(K_LEFTARROW,  (state->buttons & CONT_DPAD_LEFT)  ? true : false);
        Quake2_SendKey(K_RIGHTARROW, (state->buttons & CONT_DPAD_RIGHT) ? true : false);

        // A: jump
        Quake2_SendKey(K_SPACE, (state->buttons & CONT_A) ? true : false);

        // B: next weapon
        Quake2_SendKey('/', (state->buttons & CONT_B) ? true : false);

        // X: enter / use
        Quake2_SendKey(K_ENTER, (state->buttons & CONT_X) ? true : false);

        // Y: inventory
        Quake2_SendKey(K_TAB, (state->buttons & CONT_Y) ? true : false);

        // Start: escape — edge detect only (press, not hold)
        int start_now = (state->buttons & CONT_START) ? 1 : 0;
        if (start_now && !_old_start)
            Quake2_SendKey(K_ESCAPE, true);
        if (!start_now && _old_start)
            Quake2_SendKey(K_ESCAPE, false);
        _old_start = start_now;

        // R Trigger: fire
        if (state->rtrig > 64)
            button_state |= (1 << 0);

        // L Trigger: jump (alt)
        if (state->ltrig > 64)
            button_state |= (1 << 1);

        // Edge detect triggers as mouse/key events
        for (int i = 0; i < 2; i++) {
            if ((button_state & (1 << i)) && !(_old_button_state & (1 << i)))
                Quake2_SendKey(i == 0 ? K_MOUSE1 : K_SPACE, true);
            if (!(button_state & (1 << i)) && (_old_button_state & (1 << i)))
                Quake2_SendKey(i == 0 ? K_MOUSE1 : K_SPACE, false);
        }

        _old_button_state = button_state;
    MAPLE_FOREACH_END()
}

void QG_GetMouseDiff(int* dx, int* dy) {
    *dx = 0;
    *dy = 0;

    MAPLE_FOREACH_BEGIN(MAPLE_FUNC_CONTROLLER, cont_state_t, state)
        int jx = state->joyx;
        int jy = state->joyy;

        if (jx > -25 && jx < 25) jx = 0;
        if (jy > -25 && jy < 25) jy = 0;

        *dx = jx / 4;
        *dy = jy / 4;
    MAPLE_FOREACH_END()
}

int QG_Milliseconds(void) {	
    return timer_ms_gettime64();
}

void QG_CaptureMouse(void) { }
void QG_ReleaseMouse(void) { }


int main(int argc, char **argv) {
    pvr_init_params_t params = {
        { PVR_BINSIZE_32, PVR_BINSIZE_0, PVR_BINSIZE_16, PVR_BINSIZE_0, PVR_BINSIZE_16 },
        1024 * 1024,
        1,
        0,
        0,
        1,
        0
    };
    pvr_init(&params);

    int time, oldtime, newtime;
    Quake2_Init(argc, argv);
    InitKeyboard();

    oldtime = QG_Milliseconds();
    last_report = oldtime;
    
    while (1) {
        HandleInput();
        HandleKeyboard();
        
        do {
            newtime = QG_Milliseconds();
            time = newtime - oldtime;
        } while (time < 1);

        Quake2_Frame(time);
        
        // Update FPS history

    
        
        oldtime = newtime;
        thd_pass();
    }

    return 0;
}
