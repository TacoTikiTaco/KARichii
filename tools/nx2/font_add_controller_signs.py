# SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
# SPDX-License-Identifier: GPL-3.0-or-later
"""Add the direction-button and stick signs to the synthesized standard and extension fonts.

Usage: font_add_controller_signs.py <src/core/file_sys/system_archive/data> <Input Prompts folder>

The signs are Kenney's: "Input Prompts" 1.5a from https://kenney.nl/assets/input-prompts, unpacked
(Creative Commons Zero). Nintendo's extension font has each sign twice, outlined and filled:

                                 outlined       filled
  Joy-Con direction buttons      U+E0AA         U+E0EA
    right, down, up, left        U+E0AB-E0AE    (one style)
    up and down, left and right  U+E0CE, U+E0CB (one style)
    up, down, left, right alone  U+E0AF-E0B2    U+E0EB-E0EE
  +Control Pad                   U+E0D0         U+E110
    up, down, left, right        U+E0D1-E0D4    U+E111-E114
    up and down, left and right  U+E0D5, U+E0D6 U+E115, U+E116
  stick, left stick, right stick U+E0C0-E0C2    U+E100-E102
    the same, pressed            U+E0C3-E0C5    U+E103-E105

Kenney has one style of stick, and the filled control pad shows a direction by colour, which a font
has not, so those signs are the same in both places. Signs a font already has are kept. The .cpp
and .h files of both fonts are rewritten. Needs fontTools.
"""
import re
import sys
from io import BytesIO
from pathlib import Path

from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

FONTS = {'font_standard': 12, 'font_nintendo_extended': 16}  # bytes in a line of the source file
SOURCES = {'switch': 'Nintendo Switch/Fonts/kenney_input_nintendo_switch.ttf',
           'generic': 'Generic/Fonts/kenney_input_generic.ttf'}
SIGNS = {
    0xE0AA: 'switch_buttons_none',
    0xE0AB: 'switch_buttons_right_outline',
    0xE0AC: 'switch_buttons_down_outline',
    0xE0AD: 'switch_buttons_up_outline',
    0xE0AE: 'switch_buttons_left_outline',
    0xE0AF: 'switch_up_outline',
    0xE0B0: 'switch_down_outline',
    0xE0B1: 'switch_left_outline',
    0xE0B2: 'switch_right_outline',
    0xE0CB: 'switch_buttons_horizontal_outline',
    0xE0CE: 'switch_buttons_vertical_outline',
    0xE0D0: 'switch_dpad_none',
    0xE0EA: 'switch_buttons',
    0xE0EB: 'switch_up',
    0xE0EC: 'switch_down',
    0xE0ED: 'switch_left',
    0xE0EE: 'switch_right',
    0xE110: 'switch_dpad',
}
for first in (0xE0D1, 0xE111):
    for i, name in enumerate(('up', 'down', 'left', 'right', 'vertical', 'horizontal')):
        SIGNS[first + i] = f'switch_dpad_{name}_outline'
for first in (0xE0C0, 0xE100):
    for i, name in enumerate(('generic_stick', 'switch_stick_l', 'switch_stick_r')):
        SIGNS[first + i] = name
        SIGNS[first + 3 + i] = f'{name}_press'


def main(data_dir, prompts_dir):
    sources = {key: TTFont(prompts_dir / path) for key, path in SOURCES.items()}
    round_button = sources['switch']['glyf']['switch_button_a']
    for name, line in FONTS.items():
        cpp, header = data_dir / f'{name}.cpp', data_dir / f'{name}.h'
        text = cpp.read_text()
        body = text[text.index('{{') + 2:text.index('}};')]
        old = bytes(int(b, 16) for b in re.findall(r'0x([0-9a-fA-F]{2})', body))
        font = TTFont(BytesIO(old), recalcTimestamp=False)
        cmap, glyf, hmtx = font.getBestCmap(), font['glyf'], font['hmtx']
        # Kenney's round buttons get the size of the font's own; every sign is centred like them.
        button = glyf[cmap[0xE0A0]]
        scale = (button.xMax - button.xMin) / (round_button.xMax - round_button.xMin)
        x, y = (button.xMin + button.xMax) / 2, (button.yMin + button.yMax) / 2
        advance = hmtx[cmap[0xE0A0]][0]
        added = []
        for code_point, sign in sorted(SIGNS.items()):
            if code_point in cmap:
                continue
            source = sources[sign.split('_')[0]]['glyf']
            box = source[sign]
            recording, pen = DecomposingRecordingPen(source), TTGlyphPen(None)
            box.draw(recording, source)
            recording.replay(TransformPen(pen, (scale, 0, 0, scale, x - scale * (box.xMin + box.xMax) / 2,
                                                y - scale * (box.yMin + box.yMax) / 2)))
            glyph_name = f'uni{code_point:04X}'
            glyf[glyph_name] = pen.glyph(round=round)
            glyf[glyph_name].recalcBounds(glyf)
            hmtx[glyph_name] = (advance, glyf[glyph_name].xMin)
            for table in font['cmap'].tables:
                if table.isUnicode():
                    table.cmap[code_point] = glyph_name
            added.append(code_point)
        font.setGlyphOrder(list(glyf.glyphOrder))
        out = BytesIO()
        font.save(out)
        new = out.getvalue()
        digits = '0x%02X' if name == 'font_nintendo_extended' else '0x%02x'
        lines = ['    ' + ', '.join(digits % b for b in new[i:i + line]) + ','
                 for i in range(0, len(new), line)]
        size = r'std::array<unsigned char, \d+>', f'std::array<unsigned char, {len(new)}>'
        cpp.write_text(re.sub(*size, text[:text.index('{{') + 2]) + '\n' + '\n'.join(lines) + '\n' +
                       text[text.index('}};'):])
        header.write_text(re.sub(*size, header.read_text()))
        print(f'{name}: {len(added)} signs added, {len(old)} -> {len(new)} bytes')


if __name__ == '__main__':
    main(Path(sys.argv[1]), Path(sys.argv[2]))
