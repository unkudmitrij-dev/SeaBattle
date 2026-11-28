# SFML 3.1.0 already scales window sizes and mouse coordinates for high DPI,
# but disables that path when creating a macOS window. Keep this local change
# reproducible on clean builds instead of modifying the build cache by hand.
set(source "${SFML_SOURCE_DIR}/src/SFML/Window/macOS/SFWindowController.mm")
file(READ "${source}" contents)
set(context "m_fullscreen    = (state == sf::State::Fullscreen) ? YES : NO;\n        m_restoreResize = NO;")
set(original "${context}\n        m_highDpi       = NO;")
set(patched "${context}\n        // SeaBattle: use the existing Retina rendering and input path.\n        m_highDpi       = YES;")

string(FIND "${contents}" "${patched}" already_patched)
if(NOT already_patched EQUAL -1)
    return()
endif()

string(FIND "${contents}" "${original}" position)
if(position EQUAL -1)
    message(FATAL_ERROR "SFML Retina patch no longer matches; review the macOS backend.")
endif()

string(REPLACE "${original}" "${patched}" contents "${contents}")
file(WRITE "${source}" "${contents}")
