#include "class/Main.hpp"
#include "class/StartupDialog.hpp"

int main() {
    unsigned int width = 1100;
    unsigned int height = 800;
    bool fullscreen = false;
    if (!ChooseGridSize(width, height, fullscreen))
        return 0;

    Main main(width, height, fullscreen);
    return 0;
}
