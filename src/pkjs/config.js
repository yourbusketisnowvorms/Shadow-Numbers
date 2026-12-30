module.exports = [
  {
    "type": "heading",
    "defaultValue": "Shadow Numbers"
  },
  {
    "type": "text",
    "defaultValue":
      '<div style="text-align:center;margin:6px 0 4px;">' +
      '  <canvas id="watchface-preview" width="260" height="260" ' +
      '    style="width:208px;height:208px;border-radius:50%;background:#0055AA;' +
      '    box-shadow:0 2px 10px rgba(0,0,0,0.28);display:inline-block;"></canvas>' +
      '  <div style="margin:8px 8px 4px;display:flex;align-items:center;gap:8px;justify-content:center;">' +
      '    <span id="preview-time-label" style="font-family:monospace;font-size:13px;min-width:48px;">10:25a</span>' +
      '    <input id="preview-time-slider" type="range" min="0" max="1439" value="625" style="flex:1;max-width:170px;">' +
      '    <button id="preview-play-btn" type="button" style="padding:3px 9px;font-size:12px;">Play</button>' +
      '  </div>' +
      '  <div id="preview-sky-label" style="font-size:11px;opacity:0.75;margin-top:2px;">Sun</div>' +
      '  <div style="margin:6px 0 2px;display:flex;gap:4px;justify-content:center;flex-wrap:wrap;">' +
      '    <button type="button" class="preview-jump-btn" data-min="450" style="padding:2px 7px;font-size:11px;">Dawn</button>' +
      '    <button type="button" class="preview-jump-btn" data-min="750" style="padding:2px 7px;font-size:11px;">Noon</button>' +
      '    <button type="button" class="preview-jump-btn" data-min="1005" style="padding:2px 7px;font-size:11px;">Low Sun</button>' +
      '    <button type="button" class="preview-jump-btn" data-min="1350" style="padding:2px 7px;font-size:11px;">Night</button>' +
      '  </div>' +
      '</div>'
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Geometry & Shadows"
      },
      {
        "type": "select",
        "messageKey": "DigitStyle",
        "defaultValue": "0",
        "label": "Digit Style",
        "options": [
          { "label": "Stacked Slabs (HH / MM)", "value": "0" },
          { "label": "Single-Row Skyline (HH:MM)", "value": "1" }
        ]
      },
      {
        "type": "select",
        "messageKey": "ShadowStyle",
        "defaultValue": "1",
        "label": "Shadow Style",
        "options": [
          { "label": "Flat Drop Shadow", "value": "0" },
          { "label": "Extruded (Crisp Shadow)", "value": "1" },
          { "label": "Extruded (Soft Shadow)", "value": "2" }
        ]
      },
      {
        "type": "select",
        "messageKey": "ShadowScale",
        "defaultValue": "1",
        "label": "Shadow Length",
        "options": [
          { "label": "Standard (1.0x)", "value": "0" },
          { "label": "Tall (1.6x)", "value": "1" },
          { "label": "Dramatic (2.4x)", "value": "2" }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "WallShadows",
        "defaultValue": true,
        "label": "Shadows on Side Walls",
        "description": "Digits shade each other's lit side walls; top faces stay bright."
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Palette"
      },
      {
        "type": "select",
        "id": "palette-preset",
        "defaultValue": "cobalt_red",
        "label": "Theme Preset",
        "options": [
          { "label": "Cobalt & Red (Default)", "value": "cobalt_red" },
          { "label": "Brutalist Concrete", "value": "concrete" },
          { "label": "Travertine / Plaster", "value": "travertine" },
          { "label": "Terracotta Courtyard", "value": "terracotta" },
          { "label": "Observatory Slate", "value": "slate" },
          { "label": "Custom", "value": "custom" }
        ]
      },
      { "type": "color", "messageKey": "BackgroundColor",  "defaultValue": "0x0055AA", "label": "Background" },
      { "type": "color", "messageKey": "ShadowColor",      "defaultValue": "0x000055", "label": "Cast Shadow" },
      { "type": "color", "messageKey": "MonolithTopColor", "defaultValue": "0xFF0000", "label": "Digit Top Face" },
      { "type": "color", "messageKey": "WallLitColor",     "defaultValue": "0xAA0000", "label": "Lit Side Wall" },
      { "type": "color", "messageKey": "WallShadowColor",  "defaultValue": "0x550000", "label": "Shaded Side Wall" },
      { "type": "color", "messageKey": "AccentColor",      "defaultValue": "0xFFFFFF", "label": "Accent Color", "description": "Used for the Sun dot and N compass marker." }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Sun & Moon Lighting"
      },
      {
        "type": "select",
        "messageKey": "SolarLightingMode",
        "defaultValue": "3",
        "label": "Lighting Mode",
        "description": "Uses your phone's location to track the Sun, Moon, and eclipses.",
        "options": [
          { "label": "Off (static studio light)", "value": "0" },
          { "label": "Moving shadow & wall flip only", "value": "1" },
          { "label": "Low-sun dimming only (keeps light dial)", "value": "2" },
          { "label": "Full day–night + moonlight & eclipses", "value": "3" }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "ShowBodyDot",
        "defaultValue": true,
        "label": "Sun / Moon Direction Dot"
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Clock & Rim"
      },
      {
        "type": "select",
        "messageKey": "RimTicksStyle",
        "defaultValue": "0",
        "label": "Compass & Rim Ticks",
        "options": [
          { "label": "None (pure courtyard)", "value": "0" },
          { "label": "Minimal (12 notches)", "value": "1" },
          { "label": "Cardinal N/E/S/W + Minor Ticks", "value": "2" },
          { "label": "Marked (12 notches + 60 dots)", "value": "3" }
        ]
      },
      {
        "type": "select",
        "messageKey": "TimeMode",
        "defaultValue": "0",
        "label": "Time Format",
        "options": [
          { "label": "12-hour", "value": "0" },
          { "label": "24-hour", "value": "1" }
        ]
      },
      {
        "type": "toggle",
        "messageKey": "LeadingZero",
        "defaultValue": true,
        "label": "Show Leading Zero (09 vs 9)"
      },
      {
        "type": "select",
        "messageKey": "DateDisplay",
        "defaultValue": "2",
        "label": "Date Readout",
        "options": [
          { "label": "None", "value": "0" },
          { "label": "Day (29)", "value": "1" },
          { "label": "Weekday (TUE)", "value": "7" },
          { "label": "Month (DEC)", "value": "8" },
          { "label": "Weekday + Day (TUE 29)", "value": "2" },
          { "label": "Month + Day (DEC 29)", "value": "3" },
          { "label": "Month/Day (12/29)", "value": "4" },
          { "label": "Day/Month (29/12)", "value": "5" },
          { "label": "Full (TUE DEC 29)", "value": "6" }
        ]
      }
    ]
  },
  {
    "type": "submit",
    "defaultValue": "Save Settings"
  }
];
