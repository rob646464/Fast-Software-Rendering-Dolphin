# This build only has the software renderer. The OpenGL code is only used to present its frames
# (with post-processing and the on-screen display); it isn't a selectable backend.
add_subdirectory(OGL)
add_subdirectory(Software)
