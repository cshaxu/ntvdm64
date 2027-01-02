; WIN_VERSION selects Windows 3.x input and timing semantics.
%if EDITOR_VERSION <= 32
%define WIN_VERSION EDITOR_VERSION
%else
%define EDITOR_CHILD_GEOMETRY 1
%define W9X_INDICATOR 'test/integration/observation/w9x-indicator.inc'
%define W31_EDITOR_WELCOME 'editor-welcome.inc'
%define W31_EDITOR_GEOMETRY 'editor-text-child.inc'
%if EDITOR_VERSION = 95 || EDITOR_VERSION = 98
    %define W31_AUDIO 2
    %define W9X_DISPLAY 1
    %define EDITOR_START_PROMPTS 1
%endif
%if EDITOR_VERSION = 95
    %define EDITOR_DOS_FIRST 1
    %define EDITOR_DISMISS 1
    %define EDITOR_WELCOME_BYTES 0xbb,0xb6,0xd3,0xad
%elif EDITOR_VERSION = 98
    %define EDITOR_DISMISS 1
    %define EDITOR_WELCOME_BYTES 0xbb,0xb6,0xd3,0xad,0xbd,0xf8,0xc8,0xeb,0x20,'Windows 98'
%endif
%endif
%if EDITOR_VERSION = 30
    %define W31_EXPECTED_VERSION 0x0300
    %define EDITOR_SELECT_MOUSE 1
    %define EDITOR_BATCH 1
%else
    %define EDITOR_SELECT_MOUSE 0
%endif
%if EDITOR_VERSION = 31
    %define EDITOR_PLAY_MCI 1
%endif
%define EDITOR_WIN95_FILES (EDITOR_VERSION = 95)
%define EDITOR_BOOT9X (EDITOR_VERSION > 32)
%define EDITOR_WINDOWS95 1
%define EDITOR_CHECK_SCREEN 1
%define EDITOR_GUEST_INPUT 1
%define EDITOR_FULLSCREEN 1
%define EDITOR_FRONTEND 1
%define EDITOR_FRONTEND_KEYS 1
%define SAVE_WITNESS 1
%define MOUSE_MENU 1
%define DOSONLY 0
%define FIRST_DOS 0
%define W31_EXIT_RETURN_TRACE 1
%define W31_EDITOR_DEST W31_INSTALL
%define W31_EDITOR_ACTIONS 'editor-actions.inc'
%define W31_EDITOR_ROUTINES 'editor-routines.inc'
%define W31_EDITOR_DATA 'editor-data.inc'
%define W31_EDITOR_EVENTS 'editor-events.inc'
%define W31_EDITOR_KEY 'editor-production-key.inc'
%define W31_EDITOR_FRONTEND 'frontend-mouse-request.inc'
%include 'win31_startup_contract.asm'
