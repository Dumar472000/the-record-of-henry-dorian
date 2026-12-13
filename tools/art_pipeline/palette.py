"""Canonical Art Bible pigment palettes for The Record of Henry Dorian.

Pure black (#000000) and sterile pure white (#FFFFFF) are strictly forbidden.
"""

from __future__ import annotations

PALETTES: dict[str, list[tuple[int, int, int]]] = {
    "monet_night": [
        (0x18, 0x1C, 0x32),  # Prussian Midnight (deep ink)
        (0x27, 0x31, 0x4F),  # Storm Indigo
        (0x4C, 0x5E, 0x7D),  # Slate Mist
        (0x75, 0x8B, 0xA8),  # Moonlit Haze
        (0x9F, 0xB4, 0xC7),  # Silver Lining
        (0xE8, 0xF1, 0xF5),  # Diamond Moonlight
    ],
    "white_expanse": [
        (0x1E, 0x25, 0x38),  # Glacial Charcoal (deep ink)
        (0x34, 0x43, 0x5E),  # Pine Shadow
        (0x4A, 0x5D, 0x7A),  # Alpine Blue-Gray
        (0x7B, 0x93, 0xB0),  # Blizzard Mid
        (0xA8, 0xBD, 0xD1),  # Frost Wash
        (0xD3, 0xDC, 0xDE),  # Soft Drift
        (0xED, 0xEA, 0xE1),  # Cold-Press Cream
        (0xB8, 0x3B, 0x44),  # Rabbit Crimson (Act I accent)
    ],
    "dhurwin_pastel": [
        (0x1E, 0x25, 0x38),  # Glacial Charcoal
        (0x3A, 0x2B, 0x28),  # Burnt Umber (warm ink)
        (0x4A, 0x5D, 0x7A),  # Alpine Blue-Gray
        (0x52, 0x6F, 0x63),  # Deep Evergreen
        (0x6F, 0x8F, 0x7D),  # Pine Pastel
        (0xA8, 0xBD, 0xD1),  # Frost Wash
        (0xED, 0xEA, 0xE1),  # Cold-Press Cream
        (0xB8, 0x79, 0x4C),  # Cedar Bark
        (0xD9, 0xA7, 0x60),  # Lantern Ochre
        (0xE8, 0x9B, 0x7C),  # Ember Apricot
        (0xF7, 0xE3, 0xBE),  # Candle Wax
    ],
    "epilogue_dawn": [
        (0x3B, 0x2F, 0x2F),  # Sepia Quill
        (0x6B, 0x54, 0x52),  # Warm Study Shadow
        (0x9E, 0x7E, 0x76),  # Dusty Rose Ink
        (0xD9, 0x9B, 0x9B),  # Dawn Rose
        (0xE6, 0xC2, 0x7A),  # Quiet Gold
        (0xEF, 0xE5, 0xD1),  # Aged Parchment
    ],
}

FORBIDDEN_COLORS: set[tuple[int, int, int]] = {
    (0, 0, 0),
    (255, 255, 255),
}
