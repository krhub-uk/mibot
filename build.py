"""Generate the mibot.krhub.uk holding-page skeleton (plan v1.0 link list)."""
import os, shutil, html, sys

OUT = sys.argv[1] if len(sys.argv) > 1 else "/home/claude/mibot"

# (slug, title, section, blurb)
PAGES = [
    # site-wide
    ("parts", "Parts by bag", "Your parts", "Every part, numbered by bag (3-02 = bag 3, item 2), with links to buy."),
    ("help", "Getting help", "Help", "Stuck? Where to ask, and what to tell us so we can help."),
    ("updates", "For helpers: how updates work", "Back pages", "How miBot checks for new code over Wi-Fi, and how to roll back."),
    # front
    ("ide", "Arduino IDE setup", "Front pages", "The settings miBot needs in the Arduino IDE."),
    ("start", "How to use this book", "Front pages", "Beginner and Assisted steps, QR codes, wire colours and your two guides."),
    ("power", "Power for your bench", "Front pages", "The tested bench supply, plus other options."),
    ("prep", "Prep first: done for you before you start", "Front pages", "The soldering and drilling your helper does first."),
    # part 1
    *[(f"l{n}", f"Training {n}", "Part 1 · How to Train Your miBot", f"Training {n}'s tested code will live here.") for n in range(1, 13)],
    ("1a2", "Parts with no code", "Part 1 · How to Train Your miBot", "LEDs, resistors, capacitors and transistors."),
    ("meter", "How to Train Your Multimeter", "Part 1 · How to Train Your miBot", "Continuity, voltage and reading a resistor."),
    ("rescue", "Rescue parts from old electronics", "Part 1 · How to Train Your miBot", "The treasure hunt: Diamond, Gold, Silver and Bronze."),
    ("c1", "Challenge: Running lights", "Part 1 · How to Train Your miBot", "Eight LEDs in a row; the dial sets the speed."),
    ("c2", "Challenge: Scanner headlights", "Part 1 · How to Train Your miBot", "Dials for speed and colour, a switch for rainbow."),
    ("c3", "Challenge: Defuse the box", "Part 1 · How to Train Your miBot", "A countdown on the screen. Pull the right wire!"),
    # part 2
    ("1a5", "Modules 1: lights, motion, sonar", "Part 2 · Build miBot", "Sensors that trigger things."),
    ("1a6", "Modules 2: the colour screen", "Part 2 · Build miBot", "miBot's real face."),
    ("1a7", "Modules 3: voice and both ears", "Part 2 · Build miBot", "Sound and face together."),
    ("1a8", "Modules 4: everything on the bench", "Part 2 · Build miBot", "Roll-call, then motion and camera."),
    ("1a9", "Modules 5: Wi-Fi and AI", "Part 2 · Build miBot", "Connect miBot to Claude or your preferred AI."),
    ("ch6", "Updates over Wi-Fi", "Part 2 · Build miBot", "New code without plugging in."),
    ("body", "Choose your body", "Part 2 · Build miBot", "Greyboard (tested) or 3D print (not tested by us)."),
    ("1b1", "Body 1: Cut it", "Part 2 · Build miBot", "Patterns, steel ruler, outside edges first."),
    ("patterns", "Body pattern sheets", "Part 2 · Build miBot", "Printable cut sheets for the greyboard body."),
    ("1b2", "Body 2: Glue it", "Part 2 · Build miBot", "Harden edges, square on the jig, a lid that lifts."),
    ("1b3", "Body 3: Holes, bumper and ears", "Part 2 · Build miBot", "Every hole before paint, a springy bumper, quiet ears."),
    ("paint", "Body 4: Paint it", "Part 2 · Build miBot", "Your own colours."),
    ("1b4", "Track drive", "Part 2 · Build miBot", "Motors into the tracks."),
    ("fit", "Fitting it all in", "Part 2 · Build miBot", "Where everything sits inside the body."),
    ("leads", "Making the leads", "Part 2 · Build miBot", "Crimping and labelling the JST leads."),
    ("wheels", "Wheels and tracks", "Part 2 · Build miBot", "Fitting the motors, wheels and tracks."),
    ("solder", "Soldering practice", "Part 2 · Build miBot", "Good joints, a tinned tip, fixing bridges."),
    ("1b5", "The shelf", "Part 2 · Build miBot", "The brain's circuit board and power-up checks."),
    ("1b6", "The wiring harness", "Part 2 · Build miBot", "One plug from lid to tub."),
    ("1b7", "Your build log", "Part 2 · Build miBot", "Photos of where everything goes."),
    ("1f1", "Finish line: it all fits", "Part 2 · Build miBot", "The All systems check, then: It's doing a thing!"),
    ("print", "3D-print body", "Part 2 · Build miBot", "The 3D-print body is available on request only. The tested build is the greyboard body."),
    # part 3
    ("tricks", "How changing code works", "Part 3 · Teach it tricks", "Change, upload, test, fix. Save the last good copy."),
    ("name", "Give me a name", "Part 3 · Teach it tricks", "Your own wake word."),
    ("b4", "Pet me", "Part 3 · Teach it tricks", "Stroke the roof: purr."),
    ("whoops", "Whoops", "Part 3 · Teach it tricks", "Edge: looks down, reverses. Bleep bleep."),
    ("ouch", "Ouch", "Part 3 · Teach it tricks", "Bumper: wince, backs off."),
    ("turbo", "Turbo", "Part 3 · Teach it tricks", "Top speed: go-fast face, zoom."),
    ("fright", "Fright", "Part 3 · Teach it tricks", "Loud bang: wide eyes."),
    ("bored", "Bored", "Part 3 · Teach it tricks", "Nobody moves: yawns, sleeps."),
    ("explore", "Exploring", "Part 3 · Teach it tricks", "Dish sweeps, scanner lights."),
    ("listen", "Listening", "Part 3 · Teach it tricks", "Talking: ear-tilt face."),
    ("emergency", "Emergency", "Part 3 · Teach it tricks", "Tipped over: red lights."),
    ("dark", "Can't see", "Part 3 · Teach it tricks", "Dark: headlights on."),
    ("b5", "Lights that mean something", "Part 3 · Teach it tricks", "Reversing, indicators, disco."),
    ("dance", "Dance mode", "Part 3 · Teach it tricks", "Routine, dancing face, party lights."),
    ("standby", "Standby", "Part 3 · Teach it tricks", "Digital rain while waiting or updating."),
    ("check", "All systems check", "Part 3 · Teach it tricks", "Every module tested in turn, with a tick each."),
    ("house", "Around the house", "Part 3 · Teach it tricks", "Reacts to other devices."),
    # part 4
    ("s2", "Battery, button and dock", "Part 4 · What comes next", "The battery and the on/off button. No dock in V1: charge through the USB-C. Docking is an optional level-up."),
    ("s3", "Stage 3: The Garage", "Part 4 · What comes next", "Speakers and a test bench."),
    ("s5", "Stage 5: Buddy to buddy", "Part 4 · What comes next", "Greetings and walkie-talkie."),
    ("more", "More ideas", "Part 4 · What comes next", "Where to go after the book."),
    # back
    ("filming", "Filming your build", "Back pages", "Staying safe on camera, and sharing your build."),
    ("nuggets", "Nuggets", "Back pages", "Check your nugget answers."),
    ("glossary", "Glossary", "Back pages", "Words from the book, in plain English."),
    ("wires", "Wire chart", "Back pages", "Wire sizes (AWG and copper diameter), where each is used on miBot, safe current, measuring unlabelled wire, and spotting copper-clad aluminium."),
    ("labels", "Tub and bag labels", "Back pages", "Print-and-stick labels for project tubs and part bags."),
    ("pins", "Pin map cheat-sheet", "Back pages", "Which pin does what."),
    ("scores", "Scoreboard and ranks", "Back pages", "Apprentice to Master Builder."),
    ("learn", "Want to know more?", "Back pages", "The reading list: Arduino, Espressif, Adafruit, Random Nerd Tutorials."),
    ("thanks", "Thank yous", "Back pages", "Credits to the original makers who inspired miBot."),
]

CSS = """@import url('https://fonts.googleapis.com/css2?family=Fredoka:wght@500;600&family=Atkinson+Hyperlegible:wght@400;700&display=swap');
:root{--green:#2e9e5b;--green-dk:#1f6e40;--amber:#f5a623;--ink:#1d2a24;--muted:#5b6b62;--bg:#f6faf7;--card:#fff;--line:#d8e5dc}
@media (prefers-color-scheme:dark){:root{--ink:#e6f0ea;--muted:#9fb3a7;--bg:#111814;--card:#18221c;--line:#2a3830;--green-dk:#5fd08f}}
*{box-sizing:border-box}
html{-webkit-text-size-adjust:100%}
body{margin:0;background:var(--bg);color:var(--ink);font:18px/1.55 "Atkinson Hyperlegible",system-ui,sans-serif}
a{color:var(--green-dk);text-underline-offset:3px}
.top{background:var(--green);color:#fff;padding:14px 20px;display:flex;align-items:center;gap:10px}
.top a{color:#fff;text-decoration:none;font:600 1.3rem "Fredoka",sans-serif}
.dot{width:12px;height:12px;border-radius:50%;background:var(--amber);box-shadow:0 0 10px var(--amber)}
main{max-width:720px;margin:0 auto;padding:28px 20px 48px}
h1,h2,h3{font-family:"Fredoka",sans-serif;font-weight:600;line-height:1.2;margin:.2em 0 .4em}
h1{font-size:2rem}
.eyebrow{color:var(--muted);font-size:.85rem;text-transform:uppercase;letter-spacing:.06em}
.link{font-family:ui-monospace,monospace;background:var(--card);border:1px solid var(--line);border-radius:8px;padding:2px 8px}
.soon{background:var(--card);border:2px dashed var(--amber);border-radius:14px;padding:18px 20px;margin:22px 0}
.soon strong{color:var(--green-dk)}
.btn{display:inline-block;background:var(--green);color:#fff;font:600 1.1rem "Fredoka",sans-serif;padding:14px 22px;border-radius:12px;text-decoration:none}
.btn[aria-disabled=true]{opacity:.55;pointer-events:none}
.tip{border-left:5px solid var(--amber);padding:6px 14px;color:var(--muted)}
ul.idx{padding-left:1.1em}
table{border-collapse:collapse;width:100%;font-size:.92rem}th,td{border-bottom:1px solid var(--line);padding:6px 8px;text-align:left;vertical-align:top}th{font-family:"Fredoka",sans-serif;font-weight:500}.tbl{overflow-x:auto}\npre.code{background:#0f1712;color:#d9f2e2;border-radius:12px;padding:14px;overflow:auto;font-size:.8rem;line-height:1.45;max-height:60vh}button.btn{border:0;cursor:pointer;margin-left:6px}\nfooter{max-width:720px;margin:0 auto;padding:0 20px 36px;color:var(--muted);font-size:.85rem}
"""


DL = {
  "veroboard": ("downloads/miBot_Veroboard_BuildSheet_V1.7.6.pdf", "Veroboard build sheet V1.7.6 (PDF, 5 pages incl. 1:1 template and cable labels)"),
  "patterns": ("downloads/miBot_Body_v2.7.5_patterns.pdf", "Body patterns v2.7.5 (PDF, 3 sheets: print at 100%)"),
  "wiring": ("downloads/miBot_Wiring_Pages_v2.6.pdf", "Wiring pages v2.6 (PDF, 10 pages: power, battery, I2C, LED chain, motors, PCA close-up, sensors, screen, sound, tinkering)"),
}

def dl_block(keys):
    items = []
    for k in keys:
        path, label = DL[k]
        if os.path.exists(os.path.join(OUT, path)):
            items.append(f'<li><a href="../{path}" download>{html.escape(label)}</a></li>')
        else:
            items.append(f'<li>{html.escape(label)}: <em>coming soon</em></li>')
    return "<h2>Downloads</h2><ul>" + "".join(items) + "</ul>"

PLUGS = [
  ("J3", "Power in, from the battery board (22 AWG)", "5V · GND", "A"),
  ("J1", "PCA9685 (servo board)", "3V3 · GND · 5V · SCL · SDA", "A"),
  ("J2", "Lasers, front + rear (one each)", "SCL · SDA · 3V3 · GND · XSHUT", "B"),
  ("J4", "LED bumper data", "OUT · BACK", "B"),
  ("J5", "Sensors (its GND is for the PIR only)", "GND · 5V · PIR · BMP-L · BMP-R", "B"),
  ("J6", "Sonar", "GND · TRIG · ECHO · 3V3", "A"),
  ("J7", "Screen (clock and data from ESP32 pins 39/40)", "3V3 · DC · RES · BLK · SDA · SCL · GND", "A"),
  ("J8", "Mics, left + right (one each)", "BCLK · WS · 3V3 · GND · SD", "A"),
  ("J9", "Encoders, left + right (one each)", "ENC · 3V3 · GND", "A"),
  ("J10", "Amp", "5V · GND · BCLK · WS · DIN", "A"),
  ("J11", "LED spoiler data", "OUT · BACK", "B"),
  ("J12", "LED bumper power", "GND · 5V", "A"),
  ("J13", "LED spoiler power", "GND · 5V", "A"),
  ("J14", "LED spare: the tinker port (end of the chain)", "OUT · BACK", "B"),
  ("J17", "Battery gauge (MAX17048)", "SCL · SDA · 3V3 · GND", "see sheet"),
  ("J18", "Tinker JST", "GPB5 · GPB6 · GPA6", "B"),
  ("J19", "Bumper GND (right-angle)", "GND · GND", "B"),
  ("J15 → J15b", "Board A to board B link (crossed lead)", "A: 3V3 · GND · 5V · SCL · SDA → B: GND · 5V · 3V3 · SCL · SDA", "A → B"),
  ("J16 → J16b", "Board A to board B data", "A: LED · TRIG · RES · BLK → B: TRIG · RES · BLK · LED", "A → B"),
  ("Tinker power", "3-pin female header", "GND · 5V · 3V3", "B"),
]

def plug_table():
    rows = "".join(f"<tr><td><strong>{html.escape(j)}</strong></td><td>{html.escape(w)}</td><td>{html.escape(o)}</td><td>{html.escape(b)}</td></tr>" for j,w,o,b in PLUGS)
    return ('<h2>Plugs (JST-XH)</h2><div class="tbl"><table><thead><tr><th>Plug</th><th>What</th><th>Pin order</th><th>Board</th></tr></thead>'
            f"<tbody>{rows}</tbody></table></div>")

LED_CHAIN = ('<h2>The LED chain</h2><p>ESP32 pin 47 → 330 Ω → J16 → J4 bumper (LEDs 1–8) → J11 spoiler front (9–16) → spoiler rear (17–24) → J14. 24 LEDs in all. '
             '<strong>J14 is the end of the chain and the tinker port:</strong> plug add-ons in there, or bridge its two pins when nothing is plugged in.</p>')

CONTENT = {
  "pins": lambda: (
    '<p>Two veroboards, each on its own shelf: <strong>board A</strong> carries the ESP32 and J1, J3, J6–J10, J12, J13; '
    '<strong>board B</strong> carries the MCP23017 and J2, J4, J5, J11, J14, J18, J19 and the tinker power header. '
    'Power comes in from the battery board through J3; board B gets all its power through J15 only.</p>'
    + plug_table() + LED_CHAIN
    + '<p class="tip">Wire colours: red = 5 V, orange = 3.3 V, black = ground. Wire sizes: every 5V, battery or motor-power wire and its GND is 22 AWG (0.64 mm); everything else 26–28 AWG (0.40–0.32 mm).</p>'
    + dl_block(["veroboard", "wiring"])),
  "1b5": lambda: (
    '<p>The shelf is where miBot\'s brain lives: two veroboards at the rear, each on its own shelf supported from the side panels. '
    'No standoffs, at least 30 mm between the boards, and room for the J15/J16 leads to rise. '
    'Keep the SD card slot (front, antenna end) clear, and no copper under the ESP32 antenna.</p>'
    '<div class="soon"><strong>Shelf heights:</strong> not given yet. They\'re set once the boards are soldered and the bottom-tub modules and motors are in.</div>'
    '<h2>Build order</h2><ol>'
    '<li>Cut the tracks and knife cuts (use the 1:1 template), then check each cut with your meter.</li>'
    '<li>Fit the 10k and the 330 Ω flat, before the ESP32 headers.</li>'
    '<li>Solder the copper-side links.</li>'
    '<li>Solder the top-side links: power and ground first.</li>'
    '<li>Fit the female headers (ESP32, MCP, tinker power).</li>'
    '<li>Fit each JST plug with its wide side where the drawing shades it.</li>'
    '<li>Do the meter checks below.</li>'
    '<li>Plug in the ESP32 and MCP, and power up from J3 (battery board) or the ESP32\'s USB-C, never both.</li></ol>''<h2>Bring-up order</h2><p>Bench 5V with no chips fitted → ESP32 → MCP → one JST plug at a time → battery last.</p>'
    '<h2>Before power-up (ESP32 and MCP not plugged in)</h2><ul>'
    '<li>3V3 to GND: no beep · 5V to GND: no beep · 3V3 to 5V: no beep · J3 5V to GND: no beep</li>'
    '<li>Across each cut: no beep</li>'
    '<li>Board A: ESP GND to J10 GND: beep · Board B: J15b GND to J2 GND: beep</li></ul>'
    '<p class="tip">Short check: power to ground, no beep. In doubt? Stop and check.</p>'
    '<h2>Template tip</h2><p>Print page 3 at 100% (check the 50 mm bar). Line the printed holes up with your board\'s holes, draw round your board, cut a 10 mm slit at each corner, and hold it with masking tape.</p>'
    '<p>Plug list and pin orders: <a href="../pins/">Pin map cheat-sheet</a>.</p>'
    + dl_block(["veroboard", "wiring"])),
}

INO = "downloads/tb_ledstrip_v1.0.ino"

def code_block(path, name):
    full = os.path.join(OUT, path)
    if not os.path.exists(full):
        return '<div class="soon"><strong>Code coming soon.</strong> It goes up once it has passed on the test build.</div>'
    src = open(full, encoding="utf-8").read()
    return (f'<h2>Get the code</h2><p><a class="btn" href="../{path}" download>Download {html.escape(name)}</a> '
            f'<button class="btn copy" type="button" data-target="code-{html.escape(name)}">Copy code</button></p>'
            f'<pre class="code"><code id="code-{html.escape(name)}">{html.escape(src)}</code></pre>'
            )

CONTENT_EXTRA = {
  "1a5": lambda: (
    '<p>Before the spoiler is glued shut, check every LED in it works. This tester walks a white dot along the chain, '
    'flashes each colour, and shows each stick in its own colour so you can spot a bad LED or joint while it\'s still easy to fix.</p>'
    '<p class="tip">Tested and passed on the test build, 2 Dec 2026.</p>'
    '<h2>Wire it (bench)</h2><ul>'
    '<li>ESP32 pin 47 → 330 Ω resistor → DIN of the spoiler <strong>front</strong> stick</li>'
    '<li>5V → 5V · GND → GND</li>'
    '<li>Front stick DOUT → rear stick DIN (the link inside the spoiler)</li></ul>'
    '<p>Short check before you plug in: power to ground, no beep. '
    'Switch miBot off at the button before plugging the USB-C in. Never battery and USB together.</p>'
    '<h2>Before you upload</h2><ul>'
    '<li>Board: ESP32-S3 (DevKitC-1, N16R8), Arduino core 3.x.</li>'
    '<li>Library: <strong>Adafruit NeoPixel</strong> by Adafruit, from the Arduino Library Manager.</li>'
    '<li>Change only the SETTINGS at the top: 16 LEDs for the spoiler on its own, or 24 (and first number 1) for the whole chain.</li></ul>'
    + code_block(INO, "tb_ledstrip_v1.0.ino")
    + '<h2>It works when…</h2><p>Open Serial Monitor at 115200. Every LED lights in order, every colour matches, '
    'and the sticks show green (spoiler front) and blue (spoiler rear). It\'s doing a thing!</p>'
    '<h2>If it doesn\'t</h2><ul><li>The dot stops: the fault is just before that LED.</li>'
    '<li>Red and green swapped everywhere: change NEO_GRB to NEO_RGB.</li>'
    '<li>Type <strong>w</strong> for steady white, then flex each joint: a flicker means a bad joint there.</li></ul>'
    '<p class="tip">Still stuck? Start fresh.</p>'
    '<p>Thanks to Adafruit for the NeoPixel library.</p>'),
}
CONTENT.update(CONTENT_EXTRA)

COPY_JS = ('<script>document.querySelectorAll("button.copy").forEach(function(b){b.addEventListener("click",function(){'
           'var t=document.getElementById(b.dataset.target).textContent;'
           'navigator.clipboard.writeText(t).then(function(){b.textContent="Copied!";setTimeout(function(){b.textContent="Copy code"},1500)});});});</script>')

INROBOT = ('<li>Board: Freenove ESP32-S3 CAM (N16R8), Arduino core 3.x.</li>'
           '<li>Plug into the <strong>COM</strong> (UART) USB-C port, with Tools → USB CDC On Boot: <strong>Disabled</strong>.</li>'
           '<li>Switch miBot off at the button before plugging the USB-C in.</li>'
           '<li><strong>USB and battery/bench power never together.</strong> Some tests say "USB is enough"; others say "bench 5 V, USB unplugged": upload first, unplug the USB, then power from J3.</li>'
           '<li>Testing on USB only? Set <strong>USB_SAFE</strong> to 1 in settings.h.</li>'
           '<li>IDE settings: see <a href="../ide/">Arduino IDE setup</a>.</li>')

def sketch(title, file, intro, setup, works, passed="19 Dec 2026"):
    return (f'<h2>{html.escape(title)}</h2><p>{intro}</p>'
            f'<p class="tip">Tested and passed on the test build, {passed}.</p>'
            f'<h3>Before you upload</h3><ul>{setup}</ul>'
            + code_block("downloads/" + file, file)
            + f'<h3>It works when…</h3><p>{works}</p>')

CONTENT_MORE = {
  "1a8": lambda: sketch("I2C roll-call", "tb_i2c_scan_v1.0.ino",
      "Plug the JST leads in one at a time and run this after each one. It lists every helper chip miBot can hear on its two-wire talk line, so you know straight away which plug is at fault.",
      INROBOT + "<li>Libraries: none to install.</li>",
      "Serial Monitor (115200) lists the chips it finds: 0x20 MCP23017, 0x29 laser, 0x40 PCA9685, 0x68 MPU6050, 0x70 PCA all-call. 0x36 (battery gauge) only shows once a protected battery is fitted.", "16 Dec 2026"),
  "1b4": lambda: sketch("PCA9685 test: servo, wheels, buzz and dish light", "tb_pca_v1.0.ino",
      "Everything that moves runs off the PCA9685. This test drives the dish servo, both wheels, the buzz motor and the dish light one at a time, plus a check of the MPU6050 beside it.",
      INROBOT + "<li>Bench 5 V into J3, USB unplugged (not the battery yet).</li><li>Wheels off the desk: stand miBot on a box. Nothing moves until you ask it to.</li><li>Libraries: none to install.</li>",
      "Each part responds to its letter in the Serial Monitor (115200). If one wheel doesn't turn but the other does, check its gearbox first: that's a mechanical fault, not wiring.", "16 Dec 2026"),
  "1a6": lambda: sketch("Screen test in miBot", "tb_screen_mibot_v1.4.ino",
      "Tests the 2-inch screen exactly as it's wired inside miBot: clock on pin 39, data on 40, DC on 2, CS to ground, with reset and backlight driven by the MCP on board B.",
      INROBOT + "<li>Library: <strong>Adafruit ST7735 and ST7789 Library</strong> (installs Adafruit GFX with it).</li><li>J16 must be plugged in: reset and backlight reach the screen through it.</li>",
      "Colour bars, text and a face appear; <strong>l</strong> toggles the backlight. Blank screen? Check J16 first, then J7.", "17 Dec 2026"),
  "b4": lambda: ('<div class="soon"><strong>Optional trick.</strong> Pet me needs the three touch pads on J18, which aren\'t in the standard build. Add them as a tinkering project.</div>'
      + sketch("Touch tester", "tb_touch_v1.0.ino",
      "Tries out a TTP223 touch pad: pet, scratch, tap and hold, and how thick a material it can feel through. The LED shows the mood miBot would feel.",
      "<li>Bench test on a spare ESP32-S3 board, plugged into its <strong>USB</strong> port with USB CDC On Boot: <strong>Enabled</strong>.</li><li>TTP223 VCC to pin 17, OUT to pin 16.</li><li>Libraries: none to install.</li>",
      "Each gesture shows up in the Serial Monitor. It works through a double layer of 2 mm greyboard; tune the thresholds once the pads are fitted.", "13 Dec 2026")),
  "check": lambda: sketch("Smoke test: every part, one letter each", "tb_mibot_smoke_v1.5.ino",
      "The all-in-one check. Type one letter and that part runs on a loop until you type <strong>x</strong>: i I2C, s screen, l lights, v servo, w/e wheels, b buzz, d dish light, k speaker, m mics, and more. <strong>a</strong> runs everything once.",
      INROBOT + "<li>Bench 5 V, USB unplugged: the servo, wheels and LEDs need J3 power.</li><li>Libraries: Adafruit ST7789 (+ GFX), Adafruit NeoPixel, VL53L0X by Pololu.</li><li>Wheels off the desk; servo free to move.</li>",
      "Every part does its thing in turn. The battery gauge waits until a protected battery is fitted. It's doing a thing!"),
  "name": lambda: ('<p>For now miBot wakes up to <strong>"Hi ESP"</strong>. Choosing your own wake word comes later, once the code for it is tested.</p>'
      '<div class="soon"><strong>Coming soon:</strong> how to set your own name.</div>'),
}
_ledstrip = CONTENT["1a5"]
CONTENT_MORE["1a5"] = lambda: (_ledstrip()
  + sketch("Senses: PIR, bumpers, sonar, lasers, encoders", "tb_sensors_v1.0.ino",
      "Checks every sense in one go: the PIR, both bumpers, the sonar, both lasers and the wheel encoders.",
      INROBOT + "<li>Bench 5 V into J3, USB unplugged.</li><li>Library: <strong>VL53L0X</strong> by Pololu.</li>",
      "Each sense reports in the Serial Monitor. Bumpers are checked every half second here, so a very quick click can be missed.", "16 Dec 2026")
  + sketch("Sonar on its real wiring", "tb_sonar_direct_v1.1.ino",
      "Tests the sonar exactly as built: trigger from the MCP, echo straight into ESP32 pin 45 through J6.",
      INROBOT + "<li>Libraries: none to install.</li>",
      "One distance line every half second. Hold a book 20–30 cm in front. Silent? Check the copper-side jumper from J6 ECHO to pin 45.", "18 Dec 2026"))
CONTENT.update(CONTENT_MORE)

LEARN = [
  ("Arduino documentation", "https://docs.arduino.cc/", "How Arduino code, libraries and the IDE work."),
  ("Espressif ESP32 Arduino docs", "https://docs.espressif.com/projects/arduino-esp32/en/latest/", "Everything about the ESP32-S3 brain in Arduino."),
  ("Adafruit Learn", "https://learn.adafruit.com/", "Friendly guides to LEDs, screens, sensors and soldering."),
  ("Random Nerd Tutorials", "https://randomnerdtutorials.com/", "Step-by-step ESP32 projects."),
]
CONTENT_LAST = {
  "patterns": lambda: ('<p>The cut sheets for the greyboard body, version 2.7.5 (the tested build). Print at 100% / actual size and check the scale bar before you cut.</p>'
      '<ul><li>The tubs split all round at 35 mm.</li><li>One 25 × 7 mm slot for the ESP32 USB-C, centred on the split.</li>'
      '<li>One 4 × 10 mm slot in the top tail for the battery board\'s charge port.</li><li>Cut every hole before you paint.</li></ul>'
      + dl_block(["patterns"])),
  "1b3": lambda: ('<p>Every hole goes in before paint. On the v2.7.5 body that includes:</p>'
      '<ul><li>The ESP32 USB-C slot: 25 × 7 mm, centred on the tub split.</li>'
      '<li>The charge slot: 4 × 10 mm in the top tail, for the battery board (glued flat behind it).</li>'
      '<li>The bumper switch holes at the nose, with a small wire hole beside each.</li></ul>'
      '<p>Then fit the springy bumper and the quiet ears.</p>'
      '<p class="tip">In doubt? Stop and check. Measure twice, cut once.</p>'
      '<p>Cut lines are on the <a href="../patterns/">pattern sheets</a>.</p>'),
  "name": lambda: ('<p>Say <strong>"Hi ESP"</strong> on its own and miBot dances.</p>'
      '<div class="soon"><strong>Coming soon:</strong> spoken commands, and choosing your own wake word.</div>' + os_block()),
  "1a9": lambda: ('<p>Once miBot is on your Wi-Fi it has its own control page. On a phone or computer on the same Wi-Fi, go to '
      '<span class="link">mibot.local</span>.</p>'
      '<h2>Guard mode</h2><p>In Guard mode miBot keeps watch and lets you know if something moves. Voice control for it is coming soon.</p>'
      '<h2>Keep your secrets secret</h2><ul>'
      '<li>Your Wi-Fi name and password go in a file called <strong>secrets.h</strong> on your own computer. Never share it, post it or upload it anywhere.</li>'
      '<li>Don\'t post Guard photos, or anything that shows where you live.</li>'
      '<li>Using an AI app? Use your adult\'s AI app together.</li></ul>' + os_block()),
  "more": lambda: ('<p>Ideas for after the book. The first one is a level-up you can prepare now.</p>'
      '<h2>Level-up: docking prep</h2><p>miBot V1 has no dock: you charge through the USB-C. If you want to add a pogo-pin dock later, prepare for it while miBot is open:</p>'
      '<ul><li>Run a spare 22 AWG (0.64 mm) red and black pair from the battery board area, and coil it in reserve.</li>'
      '<li>A dock\'s + goes through a 1N5819 diode (stripe towards the board) into the battery board\'s 5V in.</li>'
      '<li><strong>Never</strong> feed a dock into the battery board\'s USB-A output pads.</li>'
      '<li><strong>Never</strong> feed the battery + directly from a dock or charger.</li></ul>'
      '<p class="tip">Adult only for anything that touches the battery. In doubt? Stop and check.</p>'
      '<p>Wiring for this is on the Battery page of the <a href="../pins/">wiring pages</a>.</p>'),
  "learn": lambda: ('<p>Want to know more? These are the places we go to learn. Every "Want to know more?" box in the book links here.</p><ul>'
      + "".join(f'<li><a href="{u}" rel="noopener">{html.escape(t)}</a>: {html.escape(d)}</li>' for t,u,d in LEARN)
      + '</ul>'),
}
CONTENT_LAST["ide"] = lambda: ('<p>miBot uses two routines in the Arduino IDE. Most of the time you only need the first.</p>'
    '<div class="soon"><strong>Warning:</strong> Tools → Erase All Flash Before Sketch Upload: <strong>always Disabled</strong>. Turning it on wipes miBot\'s voice model.</div>'
    '<h2>1. Every upload</h2><ul>'
    '<li>Use the <strong>newest esp32 package</strong> (Boards Manager).</li>'
    '<li><strong>Partition Scheme:</strong> Custom. The partitions.csv file sits in the sketch folder.</li>'
    '<li><strong>Port:</strong> the board\'s <strong>COM</strong> (UART) USB-C socket.</li>'
    '<li><strong>USB CDC On Boot:</strong> Disabled.</li>'
    '<li><strong>PSRAM:</strong> OPI PSRAM.</li>'
    '<li>On USB only? Set <strong>USB_SAFE</strong> to 1 in settings.h.</li></ul>'
    '<h2>2. Only when the voice model is missing</h2>'
    '<p>Do this once if miBot says <em>"voice: off - no voice model"</em>, or after a new board, an esp32 package update or a flash erase:</p><ol>'
    '<li>Set the Partition Scheme to <strong>ESP SR 16M</strong> and turn Wi-Fi off.</li>'
    '<li>Upload once.</li>'
    '<li>Set the Partition Scheme back to <strong>Custom</strong> and carry on with routine 1.</li></ol>'
    '<p class="tip">USB and battery/bench power never together. Switch miBot off at the button before plugging in; the J3 lead is either fully in or fully out.</p>')
CONTENT_LAST["nuggets"] = lambda: ('<div class="soon"><strong>Coming soon.</strong> A place to check your nugget answers. The answers are never printed in the book, and this page won\'t save anything or use cookies.</div>')
CONTENT_LAST["start"] = lambda: ('<p>Beginner steps are for you; Assisted steps are where your helper joins in. Each chapter has a QR code and a short link to its page here.</p>'
    '<h2>Meet miBot\'s moods</h2><p>miBot wakes up <strong>Calm</strong>. Hold two touch pads for 3 seconds to switch it to <strong>Needy</strong>.</p>'
    '<div class="soon"><strong>Coming soon:</strong> the full guide to using this book.</div>')
CONTENT.update(CONTENT_LAST)

GO_PAGE = """<!doctype html><html lang="en-GB"><head><meta charset="utf-8"><meta name="robots" content="noindex">
<meta http-equiv="refresh" content="0; url={target}"><link rel="canonical" href="{target}"><title>Want to know more? · miBot</title></head>
<body><p>Taking you to <a href="{target}">{target}</a>…</p></body></html>
"""

import csv as _csv
def parts_page():
    path = os.path.join(OUT, "downloads", "mibot_parts_v1.1.csv")
    if not os.path.exists(path):
        return '<div class="soon"><strong>Coming soon.</strong></div>'
    rows = list(_csv.DictReader(open(path, encoding="utf-8")))
    out = ['<p>Every part, numbered by bag: <strong>3-02</strong> means bag 3, item 2. Quantities are for one miBot. '
           'Links go to one place to buy each part; any equivalent part works.</p>',
           '<p><a class="btn" href="../downloads/mibot_parts_v1.1.csv" download>Download the parts list (CSV)</a></p>']
    bags = {}
    for r in rows:
        bags.setdefault((int(r["bag"]), r["bag_name"]), []).append(r)
    for (b, name), items in sorted(bags.items()):
        trs = []
        for r in items:
            link = f'<a href="{html.escape(r["buy_link"])}" rel="noopener nofollow">Buy</a>' if r["buy_link"] else "—"
            _o = r.get("optional", "").strip().lower(); opt = (" <em>(pending)</em>" if _o == "pending" else " <em>(optional)</em>") if _o else ""
            note = html.escape(r.get("note", ""))
            trs.append(f'<tr><td><strong>{html.escape(r["code"])}</strong></td><td>{html.escape(r["part"])}{opt}'
                       f'{"<br><small>" + note + "</small>" if note else ""}</td><td>{html.escape(r["qty_per_miBot"])}</td><td>{link}</td></tr>')
        out.append(f'<h2>Bag {b}: {html.escape(name)}</h2><div class="tbl"><table><thead><tr><th>No.</th><th>Part</th><th>Qty</th><th>Buy</th></tr></thead>'
                   f'<tbody>{"".join(trs)}</tbody></table></div>')
    out.append('<p class="tip">Prices and stock change: if a link stops working, search for the part name. In doubt? Stop and check.</p>')
    return "".join(out)
CONTENT["parts"] = parts_page

def os_block():
    if not os.path.exists(os.path.join(OUT, "downloads", "mibot_os_v1.0.zip")):
        return '<div class="soon"><strong>Coming soon:</strong> the miBot OS download, once it has passed on the test build.</div>'
    return ('<h2>Get miBot OS v1.0</h2>'
        '<p>The whole program that runs miBot: faces, lights, sound, Ouch, Pet me, Dance, Explore, Sleepy, "Hi ESP", the Wi-Fi page and Guard mode. It starts Calm; hold two pads for 3 seconds for Needy.</p>'
        '<p class="tip">Tested and passed on the test build, 21 Dec 2026.</p>'
        '<p><a class="btn" href="../downloads/mibot_os_v1.0.zip" download>Download miBot OS v1.0 (zip)</a></p>'
        '<h3>Before you upload</h3><ol>'
        '<li>Unzip it and open <strong>mibot_os.ino</strong> in the Arduino IDE.</li>'
        '<li>Copy <strong>secrets_TEMPLATE.h</strong> to <strong>secrets.h</strong> and fill in your Wi-Fi name and password. It stays on your computer: never share it.</li>'
        '<li>First time on a board? Do the <a href="../ide/">voice-model routine</a> once (ESP SR 16M, Wi-Fi off).</li>'
        '<li>Then every upload: the <a href="../ide/">every-upload routine</a> (Partition "Custom", COM socket, CDC On Boot Disabled, OPI PSRAM).</li>'
        '<li>On USB only? Set <strong>USB_SAFE</strong> to 1 in settings.h. USB and battery/bench power never together.</li>'
        '<li>Plug the camera straight into the board: no ribbon extension.</li></ol>')

CODE_SOON = {f"l{n}" for n in range(2,13)} | {"c1","c2","c3"}

def page(title, body, depth):
    root = "../" * depth
    return f"""<!doctype html>
<html lang="en-GB">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>{html.escape(title)} · miBot</title>
<link rel="stylesheet" href="{root}assets/site.css">
</head>
<body>
<header class="top"><span class="dot" aria-hidden="true"></span><a href="{root or './'}">miBot</a></header>
<main>
{body}
</main>
<footer>miBot · Wire it · Code it · Build it. Code is MIT licensed; guides are CC BY 4.0. <a href="{root}thanks/">Thank yous</a> · <a href="{root}help/">Getting help</a></footer>
</body>
</html>
"""

def holding(slug, title, section, blurb):
    t = html.escape(title)
    if slug in CODE_SOON:
        body = f"""<p class="eyebrow">{html.escape(section)}</p>
<h1>{t}</h1>
<p>{html.escape(blurb)}</p>
<div class="soon"><strong>Code coming soon.</strong> The tested code for <em>{t}</em> goes up here once it has passed on the test build. Your QR code is working, so keep the book handy and check back.</div>
<p class="tip">In doubt? Stop and check.</p>
<p>Short link: <span class="link">mibot.krhub.uk/{slug}</span></p>"""
        return page(title, body, 1)
    if slug in CONTENT:
        body = f"""<p class="eyebrow">{html.escape(section)}</p>
<h1>{t}</h1>
{CONTENT[slug]()}
{COPY_JS}
<p>Short link: <span class="link">mibot.krhub.uk/{slug}</span></p>"""
        return page(title, body, 1)
    body = f"""<p class="eyebrow">{html.escape(section)}</p>
<h1>{t}</h1>
<p>{html.escape(blurb)}</p>
<div class="soon"><strong>Coming soon.</strong> This page will hold everything for <em>{t}</em>: the tested code with a copy button, a download, and the full chapter. Your QR code is working, so keep the book handy and check back.</div>
<p class="tip">In doubt? Stop and check.</p>
<p>Short link: <span class="link">mibot.krhub.uk/{slug}</span></p>"""
    return page(title, body, 1)

def landing():
    sections = {}
    for s, t, sec, _ in PAGES:
        sections.setdefault(sec, []).append((s, t))
    idx = "\n".join(
        f"<h2>{html.escape(sec)}</h2>\n<ul class=\"idx\">" +
        "".join(f'<li><a href="{s}/">{html.escape(t)}</a> <span class="link">/{s}</span></li>' for s, t in items) +
        "</ul>" for sec, items in sections.items())
    body = f"""<p class="eyebrow">Free book · Wire it · Code it · Build it</p>
<h1>Build your own miBot</h1>
<p>miBot is a desk buddy you wire, code and build yourself, one training at a time. The book is free for everyone.</p>
<p><a class="btn" href="#" aria-disabled="true">Build book coming in 2027</a></p>
<div class="soon"><strong>The free build book is coming in 2027.</strong> Every page the book links to is already here, with tested code, the parts list, wiring and patterns. More code arrives as each chapter passes its test.</div>
{idx}"""
    return page("Build your own miBot", body, 0)

NOT_FOUND = """<!doctype html>
<html lang="en-GB"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Not found · miBot</title><link rel="stylesheet" href="/assets/site.css">
<script>
(function(){var p=location.pathname,l=p.toLowerCase().replace(/\\/+$/,'');
 if(l!==p.replace(/\\/+$/,'')&&l){location.replace(l+'/'+location.search+location.hash);}})();
</script></head>
<body><header class="top"><span class="dot" aria-hidden="true"></span><a href="/">miBot</a></header>
<main><h1>Whoops! miBot can't find that page</h1>
<p>Check the short link in your book (all lower case, like <span class="link">mibot.krhub.uk/l3</span>), or start from the <a href="/">home page</a>.</p>
<p class="tip">Still stuck? Start fresh.</p></main></body></html>
"""

def main():
    if os.path.exists(OUT):
        for name in os.listdir(OUT):
            if name in (".git", "downloads"):
                continue
            p = os.path.join(OUT, name)
            shutil.rmtree(p) if os.path.isdir(p) else os.remove(p)
    os.makedirs(os.path.join(OUT, "assets"), exist_ok=True)
    os.makedirs(os.path.join(OUT, "go"), exist_ok=True)
    w = lambda rel, txt: open(os.path.join(OUT, rel), "w", encoding="utf-8").write(txt)
    w("assets/site.css", CSS)
    w("index.html", landing())
    w("404.html", NOT_FOUND)
    w("CNAME", "mibot.krhub.uk\n")
    w(".nojekyll", "")
    w("go/README.md", "Redirects for 'Want to know more?' boxes: go/<chapter-link>-1/ -> /learn/ by default. Set a specific target per link in GO_TARGETS when 6 sends one.\n")
    slugs = [p[0] for p in PAGES]
    assert len(slugs) == len(set(slugs)), "duplicate slug"
    for s, t, sec, b in PAGES:
        os.makedirs(os.path.join(OUT, s), exist_ok=True)
        w(f"{s}/index.html", holding(s, t, sec, b))
    for sl in slugs:
        os.makedirs(os.path.join(OUT, "go", f"{sl}-1"), exist_ok=True)
        w(f"go/{sl}-1/index.html", GO_PAGE.format(target="/learn/"))
    w("links.txt", "\n".join(["/"] + [f"/{s}" for s in slugs]) + "\n")
    w("README.md", """# mibot.krhub.uk

The free companion site for the miBot book. Every short link printed in the book is a folder here with its own `index.html`, so a QR code never breaks.

- `links.txt` lists every printed link (frozen 12 Dec 2026).
- Code is published only from Test_Bench_Library, once its README says "passed on Kyle's buddy".
- `go/<chapter-link>-<n>/` are the only redirects ("Want to know more?").
- Licences: code MIT, guides CC BY 4.0.
""")
    print(f"{len(slugs)} pages + landing + 404 -> {OUT}")

main()
