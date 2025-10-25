# Leonardo Script

Leonardo Script is a tiny interpreter implemented for Arduino-compatible
microcontrollers (designed for boards that support HID like the Arduino
Leonardo, Micro, or Pro Micro). It allows you to upload small scripts over
Serial and have the board send keyboard and mouse events to the connected
computer, plus basic scripting features: variables, control flow and timing.

## Features

- Simple, human-readable scripting language
- Variables, increments/decrements, conditionals, for/while loops
- Keyboard and mouse HID commands (via `Keyboard` and `Mouse` libraries)
- Script storage in RAM and optional persistence to EEPROM slots
- Controlled via Serial Monitor commands (load/run/store/restore/etc.)

## Quickstart

1. Hardware: use a board that supports USB HID (Arduino Leonardo, Micro,
   Pro Micro or any ATmega32U4-based board). Using a non-HID board (e.g.
   Uno) will not produce keyboard/mouse events.

2. Open `LeonardoScript.ino` in the Arduino IDE.

3. Select the correct board and port (Tools → Board → Arduino Leonardo or
   similar). Upload the sketch.

4. Open the Serial Monitor at 9600 baud. You should see the welcome banner.

5. To create/upload a script to a RAM slot, in the Serial Monitor type:

   load <slot>

   Then paste lines of your script. Finish by sending a line containing only
   EOF (case-insensitive). Example:

   load 0
   type "Hello World"
   key ENTER
   EOF

   The sketch will confirm how many characters were loaded into the slot.

6. Run a script with:

   run <slot>

   Use `view <slot>` to see the script currently in a RAM slot.

## Serial Commands

- load <slot> --> enter a script into RAM slot (type EOF on a new line to end)
- run <slot> --> execute the script stored in RAM slot
- view <slot> --> print the script stored in RAM slot
- clear <slot> --> clear RAM slot
- store <slot> --> save RAM slot to EEPROM
- restore <slot> --> restore slot from EEPROM into RAM
- list ram --> list RAM slot usage
- list eeprom --> check which EEPROM slots appear saved
- list vars --> list interpreter variables
- syntax --> show language syntax (also printed by the sketch)
- examples --> show sample scripts
- info --> system information (slot sizes, free RAM, limits)

## Script language (overview)

The language is intentionally minimal. Key points:

- Variables: `let x = 10`, `inc x`, `dec x`.
- Conditionals: `if <cond>` ... `endif` (supports `>`, `<`, `>=`, `<=`, `==`, `!=`, `=`).
- For loop: `for i = 0 to 10` ... `endfor`.
- While loop: `while x < 10` ... `endwhile` (limited iterations to avoid lockups).
- Print: `print "text"` or `print varName`.
- Keyboard: `type "Hello"`, `key ENTER`, `hotkey CTRL SHIFT T`.
- Mouse: `mouse move dx dy`, `mouse click [right|middle]`.
- Delay: `wait 1000` (milliseconds).

Notes and limits (from the sketch):

- Number of RAM slots: 3 (`SLOT_COUNT`)
- Size per slot (bytes): 300 (`SLOT_SIZE`) --> scripts larger than this will be truncated when stored to EEPROM
- Max variables: 20 (`MAX_VARS`)
- Max script lines for execution: 100 (`MAX_LINES`)

## EEPROM and persistence

Use `store <slot>` to write a RAM slot to EEPROM and `restore <slot>` to load
it back. Each slot uses `SLOT_SIZE` bytes; the sketch writes a terminating NUL
('\'0') for unused space when storing.

Be mindful of EEPROM write endurance if you frequently write slots. Only
store when you need persistence.

## Example scripts

1. Hello World (slot 0):

   type "Hello World"
   key ENTER

2. Counter (prints numbers via keyboard):

   let count = 0
   for i = 1 to 5
   type "Count: "
   print i
   key ENTER
   wait 200
   endfor

3. Mouse mover (move right 50px five times):

   for i = 1 to 5
   mouse move 50 0
   wait 100
   endfor

To test an example, use `load <slot>`, paste the example lines and `EOF`, then
`run <slot>`.

## Safety & troubleshooting

- WARNING: While the sketch can send keyboard and mouse events, this can be
  disruptive --> your computer may receive unexpected input. Test with a safe
  text editor open and save often.
- If your board starts sending keys immediately after upload, open the
  Serial Monitor (9600 baud) to regain control. Use `clear <slot>` or
  re-upload a safe sketch if needed.
- Ensure you selected a HID-capable board in the Arduino IDE. The Keyboard
  and Mouse libraries will not work on boards without native USB support.

## Troubleshooting tips

- Nothing happens on `run`: confirm the script was loaded with `view <slot>`.
- Keyboard/mouse don't work: confirm board type (Leonardo/Micro) and that
  the USB connection is to the host you expect.
- EEPROM appears empty after restore: ensure you previously used `store <slot>`.

## License & attribution

This README documents the `LeonardoScript.ino` sketch in this repository.
Use responsibly.
Do whatever you want with it.

---

Updated README: added usage, serial commands, examples, EEPROM and safety notes.

##
