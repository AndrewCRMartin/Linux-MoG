# mog-gtk (and convert-gtk, unconvert-gtk, cpk-gtk) must draw only
# through GTK (gtk/mog_gtk.c): no Intuition
# screen, window, menu or requester, no graphics.library drawing and no
# SDL window may be linked into it. A call to one of these left in MoG's
# sources would pull in the shim's implementation and show up here.
#   cmake -DPROG=path/to/mog-gtk -P mog_gtk_no_amiga_ui.cmake
find_program(NM nm REQUIRED)
execute_process(COMMAND ${NM} --defined-only ${PROG}
                OUTPUT_VARIABLE syms RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
  message(FATAL_ERROR "nm ${PROG} failed")
endif()

set(forbidden
    # Intuition
    OpenScreen OpenScreenTags OpenWindow CloseWindow SetMenuStrip
    ClearMenuStrip Request EndRequest AutoRequest ActivateWindow
    RefreshGadgets RefreshGList OnMenu OffMenu SetPointer ClearPointer
    WBenchToFront WBenchToBack ScreenToBack
    # graphics.library
    SetAPen Move Draw RectFill Text BltBitMap SetRGB4 GetRGB4 LoadRGB4
    InitBitMap AllocRaster WritePixel InitArea AreaEnd InitTmpRas
    # moglib's Amiga UI
    ReqMessage GetAFile WaitForReq InitDBuff SwapView ClipDraw
    DoColorWindow WriteIFF
    # an SDL window
    SDL_CreateWindow)
set(found "")
foreach(f ${forbidden})
  if(syms MATCHES "[ \n][TtWw] ${f}\n")
    list(APPEND found ${f})
  endif()
endforeach()
if(found)
  message(FATAL_ERROR "${PROG} still contains Amiga UI code: ${found}")
endif()
message(STATUS "${PROG}: no Amiga UI code linked")
