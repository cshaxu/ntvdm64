; The three enhanced-mode guests share the Win16 controller. Only
; Windows 3.0 uses WINOLDAP selection and only Windows 3.1 exercises MCI.
%if WIN_VERSION = 30
    %define W31_EXPECTED_VERSION 0x0300
    %define EDITOR_SELECT_MOUSE 1
    %define EDITOR_BATCH 1
%else
    %define EDITOR_SELECT_MOUSE 0
%endif
%if WIN_VERSION = 31
    %define EDITOR_PLAY_MCI 1
%endif
%define EDITOR_WIN95_FILES 0
%define EDITOR_BOOT9X 0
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
