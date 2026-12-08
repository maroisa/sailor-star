/*
 * Gentoo Wayland-only GLFW compatibility shim for Raylib + system-glfw.
 *
 * When media-libs/glfw is emerged with USE="wayland -X" and media-libs/raylib
 * is emerged with USE="system-glfw wayland", libraylib.so may retain unresolved
 * references to glfwGetX11Display / glfwGetX11Window (inside GetWindowHandle).
 *
 * Providing weak fallbacks allows clean linking and safe execution on
 * Wayland-only systems while remaining 100% transparent on X11-enabled systems
 * (where strong symbols in libglfw.so take precedence).
 */
#include <stddef.h>

#if defined(__linux__) && (defined(__GNUC__) || defined(__clang__))
__attribute__((weak)) void *glfwGetX11Display(void) {
    return NULL;
}

__attribute__((weak)) unsigned long glfwGetX11Window(void *window) {
    (void)window;
    return 0UL;
}
#endif
