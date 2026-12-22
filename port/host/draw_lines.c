#include "draw_lines.h"

bool draw_lines = true;

void draw_line(Ppu *ppu, int line) {
    if (draw_lines) {
        ppu_runLine(ppu, line);
    }
}
